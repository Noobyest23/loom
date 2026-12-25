#include "silk_runtime.h"

#include "../../instance/asset/asset.h"
#include "../../instance/asset/image.h"
#include "../../instance/asset/material.h"
#include "../../instance/asset/mesh.h"
#include "../../instance/asset/shader.h"
#include "../../instance/object/object.h"
#include "../../instance/object/object_2d/camera_2d.h"
#include "../../instance/object/object_2d/object_2d.h"
#include "../../instance/object/object_2d/sprite_2d.h"
#include "../../instance/object/object_3d/camera_3d.h"
#include "../../instance/object/object_3d/object_3d.h"
#include "../../instance/object/object_3d/primitive_3d.h"
#include "../../utils.h"

#include <silk.h>

#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
constexpr std::size_t TYPE_VEC2 = 0x4C4F4F4D00000002ULL;
constexpr std::size_t TYPE_VEC3 = 0x4C4F4F4D00000003ULL;
constexpr std::size_t TYPE_VEC4 = 0x4C4F4F4D00000004ULL;

constexpr const char* LOOM_INTERNAL_ENV = "__loom_internal";
constexpr const char* LOOM_TYPE_HELPER_FN = "__loom_type";
constexpr const char* LOOM_LIST_RESET_FN = "__loom_list_reset";
constexpr const char* LOOM_LIST_PUSH_FN = "__loom_list_push";
constexpr const char* LOOM_LIST_TAKE_FN = "__loom_list_take";
constexpr const char* LOOM_ITER_NUMS_FN = "__loom_iter_nums";
constexpr const char* LOOM_INTERNAL_SRC =
    "import list\n"
    "var __tmp_list = []\n"
    "func __loom_type(v) { return type(v) }\n"
    "func __loom_list_reset() { __tmp_list = [] }\n"
    "func __loom_list_push(v) { push(__tmp_list, v) }\n"
    "func __loom_list_take() { return __tmp_list }\n"
    "func __loom_iter_nums(l) {\n"
    "    if (type(l) == \"List\") {\n"
    "        for item in l {\n"
    "            __loom_collect_num(type(item), item)\n"
    "        }\n"
    "        return true\n"
    "    }\n"
    "    return false\n"
    "}\n";

struct NumListCollector {
    std::vector<float> numbers;
    bool valid = true;
};

thread_local NumListCollector* active_num_collector = nullptr;

SilkValue* cb_collect_num(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    if (!active_num_collector || argc < 2) {
        return silk_val_new_null();
    }
    char buf[32] = {};
    const std::size_t len = silk_val_as_string_copy(argv[0], buf, sizeof(buf));
    const std::string_view type_name(buf, len);
    if (type_name == "Int") {
        active_num_collector->numbers.push_back(static_cast<float>(silk_val_as_int(argv[1])));
    } else if (type_name == "Float") {
        active_num_collector->numbers.push_back(silk_val_as_float(argv[1]));
    } else {
        active_num_collector->valid = false;
    }
    return silk_val_new_null();
}

std::mutex& helper_vm_mutex() {
    static std::mutex mutex;
    return mutex;
}

std::unordered_map<SilkVM*, SilkVM*>& helper_vm_map() {
    static std::unordered_map<SilkVM*, SilkVM*> map;
    return map;
}

SilkVM* lookup_helper_vm(SilkVM* vm) {
    std::lock_guard<std::mutex> lock(helper_vm_mutex());
    const auto it = helper_vm_map().find(vm);
    return it == helper_vm_map().end() ? vm : it->second;
}

constexpr const char* LOOM_OBJECT_WRAPPERS =
    "var self = null\n"
    "func add_child(obj) { return self.add_child(obj) }\n"
    "func get_child(path) { return self.get_child(path) }\n"
    "func get_children() { return self.get_children() }\n"
    "func remove_child(path) { return self.remove_child(path) }\n"
    "func get_parent() { return self.get_parent() }\n"
    "func rename(name) { return self.rename(name) }\n"
    "func get_name() { return self.get_name() }\n"
    "func free() { return self.free() }\n";

constexpr const char* LOOM_OBJECT3D_WRAPPERS =
    "func translate(offset) { return self.translate(offset) }\n"
    "func rotate(degrees, axis) { return self.rotate(degrees, axis) }\n"
    "func scale(factor) { return self.scale(factor) }\n"
    "func set_position(position) { return self.set_position(position) }\n"
    "func set_rotation(rotation) { return self.set_rotation(rotation) }\n"
    "func set_scale(scale) { return self.set_scale(scale) }\n"
    "func get_position() { return self.get_position() }\n"
    "func get_rotation() { return self.get_rotation() }\n"
    "func get_scale() { return self.get_scale() }\n";

constexpr const char* LOOM_OBJECT2D_WRAPPERS =
    "func translate(offset) { return self.translate(offset) }\n"
    "func rotate(degrees) { return self.rotate(degrees) }\n"
    "func scale(factor) { return self.scale(factor) }\n"
    "func set_position(position) { return self.set_position(position) }\n"
    "func set_rotation(rotation) { return self.set_rotation(rotation) }\n"
    "func set_scale(scale) { return self.set_scale(scale) }\n"
    "func get_position() { return self.get_position() }\n"
    "func get_rotation() { return self.get_rotation() }\n"
    "func get_scale() { return self.get_scale() }\n";

template <typename T>
void destroy_userdata(void* ptr) {
    delete static_cast<T*>(ptr);
}

std::string query_type_in_vm(SilkVM* vm, const SilkValue* value) {
    if (!vm || !value) {
        return "Null";
    }
    SilkVM* query_vm = lookup_helper_vm(vm);
    SilkValue* type_val = nullptr;
    const SilkValue* args[1] = {value};
    if (!silk_call_script_fn(query_vm, LOOM_INTERNAL_ENV, LOOM_TYPE_HELPER_FN, args, 1, &type_val) || !type_val) {
        if (type_val) silk_val_free(type_val);
        return "Null";
    }
    char buf[64] = {};
    const std::size_t len = silk_val_as_string_copy(type_val, buf, sizeof(buf));
    silk_val_free(type_val);
    return std::string(buf, len);
}

std::string read_silk_string(const SilkValue* value) {
    if (!value) {
        return {};
    }
    std::string buf(256, '\0');
    std::size_t copied = silk_val_as_string_copy(value, buf.data(), buf.size());
    if (copied >= buf.size() - 1) {
        buf.resize(4096, '\0');
        copied = silk_val_as_string_copy(value, buf.data(), buf.size());
    }
    buf.resize(copied);
    return buf;
}

float read_silk_float(SilkVM* vm, const SilkValue* value) {
    if (!value) {
        return 0.0f;
    }
    const std::string t = query_type_in_vm(vm, value);
    if (t == "Int") {
        return static_cast<float>(silk_val_as_int(value));
    }
    if (t == "Float") {
        return silk_val_as_float(value);
    }
    return 0.0f;
}

std::optional<std::vector<float>> read_list_floats(SilkVM* vm, const SilkValue* value) {
    if (!vm || !value) {
        return std::nullopt;
    }
    SilkVM* query_vm = lookup_helper_vm(vm);
    NumListCollector collector;
    NumListCollector* prev = active_num_collector;
    active_num_collector = &collector;
    const SilkValue* args[1] = {value};
    SilkValue* ok_val = nullptr;
    const bool ok = silk_call_script_fn(query_vm, LOOM_INTERNAL_ENV, LOOM_ITER_NUMS_FN, args, 1, &ok_val);
    active_num_collector = prev;
    const bool is_list = ok && ok_val && silk_val_as_bool(ok_val) != 0;
    if (ok_val) silk_val_free(ok_val);
    if (!is_list || !collector.valid) {
        return std::nullopt;
    }
    return collector.numbers;
}

std::optional<glm::vec2> read_vec2(SilkVM* vm, const SilkValue* value) {
    if (const auto* v = static_cast<const glm::vec2*>(silk_val_as_userdata(value, TYPE_VEC2))) {
        return *v;
    }
    if (auto nums = read_list_floats(vm, value); nums && nums->size() == 2) {
        return glm::vec2((*nums)[0], (*nums)[1]);
    }
    return std::nullopt;
}

std::optional<glm::vec3> read_vec3(SilkVM* vm, const SilkValue* value) {
    if (const auto* v = static_cast<const glm::vec3*>(silk_val_as_userdata(value, TYPE_VEC3))) {
        return *v;
    }
    if (auto nums = read_list_floats(vm, value); nums && nums->size() == 3) {
        return glm::vec3((*nums)[0], (*nums)[1], (*nums)[2]);
    }
    return std::nullopt;
}

template <typename VecT, std::size_t TypeId>
SilkValue* make_vec_value(const VecT& v) {
    return silk_val_new_userdata(new VecT(v), TypeId, destroy_userdata<VecT>);
}

Instance* unwrap_instance(const SilkValue* value) {
    if (!value) {
        return nullptr;
    }
    return static_cast<Instance*>(silk_val_as_userdata(value, SilkRuntime::INSTANCE_TYPE_ID));
}

SilkValue* make_instance_value(Instance* instance) {
    if (!instance) {
        return silk_val_new_null();
    }
    return silk_val_new_userdata(instance, SilkRuntime::INSTANCE_TYPE_ID, nullptr);
}

SilkValue* property_to_silk_value(const PropertyValue& value) {
    return std::visit([](const auto& v) -> SilkValue* {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
            return silk_val_new_null();
        } else if constexpr (std::is_same_v<T, int>) {
            return silk_val_new_int(static_cast<int32_t>(v));
        } else if constexpr (std::is_same_v<T, float>) {
            return silk_val_new_float(v);
        } else if constexpr (std::is_same_v<T, bool>) {
            return silk_val_new_bool(v ? 1 : 0);
        } else if constexpr (std::is_same_v<T, std::string>) {
            return silk_val_new_string(v.c_str());
        } else if constexpr (std::is_same_v<T, std::shared_ptr<Instance>>) {
            return make_instance_value(v.get());
        }
    }, value);
}

bool reset_silk_list(SilkVM* vm) {
    SilkVM* list_vm = lookup_helper_vm(vm);
    SilkValue* ignored = nullptr;
    const bool ok = silk_call_script_fn(list_vm, LOOM_INTERNAL_ENV, LOOM_LIST_RESET_FN, nullptr, 0, &ignored);
    if (ignored) silk_val_free(ignored);
    return ok;
}

bool push_silk_list(SilkVM* vm, SilkValue* item) {
    SilkVM* list_vm = lookup_helper_vm(vm);
    const SilkValue* args[1] = {item};
    SilkValue* ignored = nullptr;
    const bool ok = silk_call_script_fn(list_vm, LOOM_INTERNAL_ENV, LOOM_LIST_PUSH_FN, args, 1, &ignored);
    if (ignored) silk_val_free(ignored);
    return ok;
}

SilkValue* take_silk_list(SilkVM* vm) {
    SilkVM* list_vm = lookup_helper_vm(vm);
    SilkValue* list = nullptr;
    if (!silk_call_script_fn(list_vm, LOOM_INTERNAL_ENV, LOOM_LIST_TAKE_FN, nullptr, 0, &list)) {
        if (list) silk_val_free(list);
        return nullptr;
    }
    return list;
}

SilkValue* cb_vec2_new(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    glm::vec2 v(0.0f);
    if (argc == 1) {
        v = glm::vec2(read_silk_float(vm, argv[0]));
    } else if (argc >= 2) {
        v = glm::vec2(read_silk_float(vm, argv[0]), read_silk_float(vm, argv[1]));
    }
    return make_vec_value<glm::vec2, TYPE_VEC2>(v);
}

SilkValue* cb_vec3_new(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    glm::vec3 v(0.0f);
    if (argc == 1) {
        v = glm::vec3(read_silk_float(vm, argv[0]));
    } else if (argc == 2) {
        v = glm::vec3(read_silk_float(vm, argv[0]), read_silk_float(vm, argv[1]), 0.0f);
    } else if (argc >= 3) {
        v = glm::vec3(
            read_silk_float(vm, argv[0]),
            read_silk_float(vm, argv[1]),
            read_silk_float(vm, argv[2]));
    }
    return make_vec_value<glm::vec3, TYPE_VEC3>(v);
}

SilkValue* cb_vec4_new(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    glm::vec4 v(0.0f);
    if (argc == 1) {
        v = glm::vec4(read_silk_float(vm, argv[0]));
    } else if (argc == 2) {
        v = glm::vec4(read_silk_float(vm, argv[0]), read_silk_float(vm, argv[1]), 0.0f, 0.0f);
    } else if (argc == 3) {
        v = glm::vec4(
            read_silk_float(vm, argv[0]),
            read_silk_float(vm, argv[1]),
            read_silk_float(vm, argv[2]),
            0.0f);
    } else if (argc >= 4) {
        v = glm::vec4(
            read_silk_float(vm, argv[0]),
            read_silk_float(vm, argv[1]),
            read_silk_float(vm, argv[2]),
            read_silk_float(vm, argv[3]));
    }
    return make_vec_value<glm::vec4, TYPE_VEC4>(v);
}

template <typename VecT, std::size_t TypeId, int Component>
SilkValue* cb_vec_component(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* v = argc >= 1 ? static_cast<VecT*>(silk_val_as_userdata(argv[0], TypeId)) : nullptr;
    if (!v) {
        return silk_val_new_null();
    }
    if (argc >= 2) {
        (*v)[Component] = read_silk_float(vm, argv[1]);
    }
    return silk_val_new_float((*v)[Component]);
}

template <typename VecT, std::size_t TypeId, int Dim>
SilkValue* cb_vec_to_list(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* v = argc >= 1 ? static_cast<VecT*>(silk_val_as_userdata(argv[0], TypeId)) : nullptr;
    if (!v || !reset_silk_list(vm)) {
        return silk_val_new_null();
    }
    for (int i = 0; i < Dim; ++i) {
        SilkValue* item = silk_val_new_float((*v)[i]);
        const bool ok = push_silk_list(vm, item);
        silk_val_free(item);
        if (!ok) {
            return silk_val_new_null();
        }
    }
    SilkValue* list = take_silk_list(vm);
    return list ? list : silk_val_new_null();
}

SilkValue* cb_inst_get_class_name(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_null();
    }
    return silk_val_new_string(inst->get_class_name().c_str());
}

SilkValue* cb_inst_has_property(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_bool(0);
    }
    return silk_val_new_bool(inst->has_property(read_silk_string(argv[1])) ? 1 : 0);
}

SilkValue* cb_inst_get(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_null();
    }
    return property_to_silk_value(inst->get_property(read_silk_string(argv[1])));
}

SilkValue* cb_inst_set(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 3 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_null();
    }
    const std::string name = read_silk_string(argv[1]);
    const std::string t = query_type_in_vm(vm, argv[2]);
    PropertyValue prop;
    if (t == "Int") {
        prop = static_cast<int>(silk_val_as_int(argv[2]));
    } else if (t == "Float") {
        prop = silk_val_as_float(argv[2]);
    } else if (t == "Bool") {
        prop = silk_val_as_bool(argv[2]) != 0;
    } else if (t == "String") {
        prop = read_silk_string(argv[2]);
    } else if (t == "UserData") {
        if (auto* target = dynamic_cast<Object*>(unwrap_instance(argv[2]))) {
            if (auto shared = target->weak_from_this().lock()) {
                prop = std::static_pointer_cast<Instance>(shared);
            }
        }
    }
    inst->set_property(name, prop);
    return silk_val_new_null();
}

SilkValue* cb_obj_add_child(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    auto* child_raw = argc >= 2 ? dynamic_cast<Object*>(unwrap_instance(argv[1])) : nullptr;
    if (!obj || !child_raw) {
        return silk_val_new_null();
    }
    auto child = child_raw->weak_from_this().lock();
    if (!child) {
        return silk_val_new_null();
    }
    try {
        obj->add_child(std::move(child));
    } catch (const std::exception& e) {
        std::cerr << "Silk add_child error: " << e.what() << "\n";
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_get_child(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj || argc < 2 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_null();
    }
    auto child = obj->get_child(read_silk_string(argv[1]));
    return make_instance_value(child.get());
}

SilkValue* cb_obj_get_children(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj || !reset_silk_list(vm)) {
        return silk_val_new_null();
    }
    for (const auto& child : obj->get_children()) {
        if (!child) {
            continue;
        }
        SilkValue* child_val = make_instance_value(child.get());
        const bool ok = push_silk_list(vm, child_val);
        silk_val_free(child_val);
        if (!ok) {
            return silk_val_new_null();
        }
    }
    SilkValue* list = take_silk_list(vm);
    return list ? list : silk_val_new_null();
}

SilkValue* cb_obj_remove_child(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj || argc < 2 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_null();
    }
    obj->remove_child(read_silk_string(argv[1]));
    return silk_val_new_null();
}

SilkValue* cb_obj_get_parent(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj) {
        return silk_val_new_null();
    }
    auto parent = obj->get_parent().lock();
    return make_instance_value(parent.get());
}

SilkValue* cb_obj_rename(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj || argc < 2 || query_type_in_vm(vm, argv[1]) != "String") {
        return silk_val_new_null();
    }
    obj->rename(read_silk_string(argv[1]));
    return silk_val_new_null();
}

SilkValue* cb_obj_get_name(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!obj) {
        return silk_val_new_null();
    }
    return silk_val_new_string(obj->get_name().c_str());
}

SilkValue* cb_obj_free(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (obj) {
        obj->free();
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_translate(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(vm, argv[1])) {
            obj3->translate(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(vm, argv[1])) {
            obj2->translate(*v);
        }
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_rotate(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    const float degrees = read_silk_float(vm, argv[1]);
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (argc >= 3) {
            if (auto axis = read_vec3(vm, argv[2])) {
                obj3->rotate(degrees, *axis);
            }
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        obj2->rotate(degrees);
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_scale(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(vm, argv[1])) {
            obj3->scale(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(vm, argv[1])) {
            obj2->scale(*v);
        }
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_set_position(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(vm, argv[1])) {
            obj3->set_position(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(vm, argv[1])) {
            obj2->set_position(*v);
        }
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_set_rotation(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(vm, argv[1])) {
            obj3->set_rotation(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        obj2->set_rotation(read_silk_float(vm, argv[1]));
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_set_scale(SilkVM* vm, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(vm, argv[1])) {
            obj3->set_scale(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(vm, argv[1])) {
            obj2->set_scale(*v);
        }
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_get_position(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        return make_vec_value<glm::vec3, TYPE_VEC3>(obj3->get_position());
    }
    if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        return make_vec_value<glm::vec2, TYPE_VEC2>(obj2->get_position());
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_get_rotation(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        return make_vec_value<glm::vec3, TYPE_VEC3>(obj3->get_rotation());
    }
    if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        return silk_val_new_float(obj2->get_rotation());
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_get_scale(SilkVM*, std::size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        return make_vec_value<glm::vec3, TYPE_VEC3>(obj3->get_scale());
    }
    if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        return make_vec_value<glm::vec2, TYPE_VEC2>(obj2->get_scale());
    }
    return silk_val_new_null();
}

std::string trim(std::string_view sv) {
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
        sv.remove_suffix(1);
    }
    return std::string(sv);
}

std::string strip_line_comment(const std::string& line) {
    bool in_string = false;
    bool escaped = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (escaped) {
            escaped = false;
            continue;
        }
        if (in_string) {
            if (ch == '\\') escaped = true;
            else if (ch == '"') in_string = false;
            continue;
        }
        if (ch == '"') {
            in_string = true;
        } else if (ch == '#') {
            return line.substr(0, i);
        }
    }
    return line;
}

void update_brace_depth(const std::string& code, int& depth) {
    bool in_string = false;
    bool escaped = false;
    for (char ch : code) {
        if (escaped) {
            escaped = false;
            continue;
        }
        if (in_string) {
            if (ch == '\\') escaped = true;
            else if (ch == '"') in_string = false;
            continue;
        }
        if (ch == '"') {
            in_string = true;
        } else if (ch == '{') {
            ++depth;
        } else if (ch == '}') {
            depth = std::max(0, depth - 1);
        }
    }
}

std::string default_literal_for_type(const std::string& type_name) {
    if (type_name == "String") return "\"\"";
    if (type_name == "Int") return "0";
    if (type_name == "Float") return "0.0";
    if (type_name == "Bool") return "false";
    return "null";
}

bool is_identifier_char(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_';
}

bool parse_var_declaration(const std::string& trimmed_code,
                           std::string& out_name,
                           std::string& out_type,
                           std::string& out_initializer,
                           bool& out_has_initializer,
                           bool& out_had_semicolon) {
    if (trimmed_code.size() < 4 || trimmed_code.compare(0, 3, "var") != 0 ||
        !std::isspace(static_cast<unsigned char>(trimmed_code[3]))) {
        return false;
    }

    std::size_t pos = 3;
    while (pos < trimmed_code.size() && std::isspace(static_cast<unsigned char>(trimmed_code[pos]))) {
        ++pos;
    }
    const std::size_t name_start = pos;
    while (pos < trimmed_code.size() && is_identifier_char(trimmed_code[pos])) {
        ++pos;
    }
    if (pos == name_start) {
        return false;
    }
    out_name = trimmed_code.substr(name_start, pos - name_start);
    out_type.clear();
    out_initializer.clear();
    out_has_initializer = false;
    out_had_semicolon = false;

    while (pos < trimmed_code.size() && std::isspace(static_cast<unsigned char>(trimmed_code[pos]))) {
        ++pos;
    }

    if (pos < trimmed_code.size() && trimmed_code[pos] == ':') {
        ++pos;
        while (pos < trimmed_code.size() && std::isspace(static_cast<unsigned char>(trimmed_code[pos]))) {
            ++pos;
        }
        const std::size_t type_start = pos;
        while (pos < trimmed_code.size() && is_identifier_char(trimmed_code[pos])) {
            ++pos;
        }
        if (pos == type_start) {
            throw std::invalid_argument("Expected type name after ':' for property '" + out_name + "'");
        }
        out_type = trimmed_code.substr(type_start, pos - type_start);
        while (pos < trimmed_code.size() && std::isspace(static_cast<unsigned char>(trimmed_code[pos]))) {
            ++pos;
        }
    }

    if (pos < trimmed_code.size() && trimmed_code[pos] == '=') {
        out_has_initializer = true;
        std::string rest = trim(trimmed_code.substr(pos + 1));
        if (!rest.empty() && rest.back() == ';') {
            out_had_semicolon = true;
            rest.pop_back();
            rest = trim(rest);
        }
        out_initializer = std::move(rest);
    } else if (pos < trimmed_code.size() && trimmed_code[pos] == ';') {
        out_had_semicolon = true;
    }

    return true;
}

template <typename T>
void register_if_missing(const char* name) {
    if (!Instance::is_class_registered(name)) {
        Instance::register_class(name, []() -> std::shared_ptr<Instance> {
            return std::make_shared<T>();
        });
    }
}
} // namespace

SilkRuntime::SilkRuntime()
    : vm(silk_new()),
      helper_vm(silk_new()) {
    if (!vm || !helper_vm) {
        if (helper_vm) silk_free(helper_vm);
        if (vm) silk_free(vm);
        vm = nullptr;
        helper_vm = nullptr;
        throw std::runtime_error("Failed to create Silk VM");
    }

    silk_register_c_fn(helper_vm, "__loom_collect_num", cb_collect_num, "Internal list number collector");

    if (!silk_eval_script(helper_vm, LOOM_INTERNAL_ENV, LOOM_INTERNAL_SRC)) {
        char buf[1024] = {};
        const std::size_t len = silk_get_last_error_copy(helper_vm, buf, sizeof(buf));
        silk_free(helper_vm);
        silk_free(vm);
        helper_vm = nullptr;
        vm = nullptr;
        throw std::runtime_error("Failed to initialize Silk internal helpers: " + std::string(buf, len));
    }

    {
        std::lock_guard<std::mutex> lock(helper_vm_mutex());
        helper_vm_map()[vm] = helper_vm;
    }

    silk_register_c_fn(vm, "vec2", cb_vec2_new, "Construct a 2D vector");
    silk_register_c_fn(vm, "vec3", cb_vec3_new, "Construct a 3D vector");
    silk_register_c_fn(vm, "vec4", cb_vec4_new, "Construct a 4D vector");

    silk_register_userdata_method(vm, TYPE_VEC2, "x", cb_vec_component<glm::vec2, TYPE_VEC2, 0>, "Get or set x");
    silk_register_userdata_method(vm, TYPE_VEC2, "y", cb_vec_component<glm::vec2, TYPE_VEC2, 1>, "Get or set y");
    silk_register_userdata_method(vm, TYPE_VEC2, "to_list", cb_vec_to_list<glm::vec2, TYPE_VEC2, 2>, "Convert vec2 to list");

    silk_register_userdata_method(vm, TYPE_VEC3, "x", cb_vec_component<glm::vec3, TYPE_VEC3, 0>, "Get or set x");
    silk_register_userdata_method(vm, TYPE_VEC3, "y", cb_vec_component<glm::vec3, TYPE_VEC3, 1>, "Get or set y");
    silk_register_userdata_method(vm, TYPE_VEC3, "z", cb_vec_component<glm::vec3, TYPE_VEC3, 2>, "Get or set z");
    silk_register_userdata_method(vm, TYPE_VEC3, "to_list", cb_vec_to_list<glm::vec3, TYPE_VEC3, 3>, "Convert vec3 to list");

    silk_register_userdata_method(vm, TYPE_VEC4, "x", cb_vec_component<glm::vec4, TYPE_VEC4, 0>, "Get or set x");
    silk_register_userdata_method(vm, TYPE_VEC4, "y", cb_vec_component<glm::vec4, TYPE_VEC4, 1>, "Get or set y");
    silk_register_userdata_method(vm, TYPE_VEC4, "z", cb_vec_component<glm::vec4, TYPE_VEC4, 2>, "Get or set z");
    silk_register_userdata_method(vm, TYPE_VEC4, "w", cb_vec_component<glm::vec4, TYPE_VEC4, 3>, "Get or set w");
    silk_register_userdata_method(vm, TYPE_VEC4, "to_list", cb_vec_to_list<glm::vec4, TYPE_VEC4, 4>, "Convert vec4 to list");

    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_class_name", cb_inst_get_class_name, "Get the instance class name");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "has_property", cb_inst_has_property, "Check whether a property exists");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get", cb_inst_get, "Get a property value");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "set", cb_inst_set, "Set a property value");

    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "add_child", cb_obj_add_child, "Add a child Object");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_child", cb_obj_get_child, "Find a child Object by path");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_children", cb_obj_get_children, "Get all child Objects");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "remove_child", cb_obj_remove_child, "Remove a child Object by path");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_parent", cb_obj_get_parent, "Get the parent Object");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "rename", cb_obj_rename, "Rename this Object");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_name", cb_obj_get_name, "Get the name of this Object");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "free", cb_obj_free, "Free this Object");

    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "translate", cb_obj_translate, "Translate Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "rotate", cb_obj_rotate, "Rotate Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "scale", cb_obj_scale, "Scale Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "set_position", cb_obj_set_position, "Set position of Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "set_rotation", cb_obj_set_rotation, "Set rotation of Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "set_scale", cb_obj_set_scale, "Set scale of Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_position", cb_obj_get_position, "Get position of Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_rotation", cb_obj_get_rotation, "Get rotation of Object2D/Object3D");
    silk_register_userdata_method(vm, INSTANCE_TYPE_ID, "get_scale", cb_obj_get_scale, "Get scale of Object2D/Object3D");

    register_builtin_classes();
}

SilkRuntime::~SilkRuntime() {
    if (vm) {
        {
            std::lock_guard<std::mutex> lock(helper_vm_mutex());
            helper_vm_map().erase(vm);
        }
        silk_free(vm);
        vm = nullptr;
    }
    if (helper_vm) {
        silk_free(helper_vm);
        helper_vm = nullptr;
    }
}

std::shared_ptr<SilkRuntime> SilkRuntime::global() {
    static std::shared_ptr<SilkRuntime> instance = std::make_shared<SilkRuntime>();
    return instance;
}

void SilkRuntime::register_builtin_classes() {
    register_if_missing<Object>("Object");
    register_if_missing<Object2D>("Object2D");
    register_if_missing<Camera2D>("Camera2D");
    register_if_missing<Sprite2D>("Sprite2D");
    register_if_missing<Object3D>("Object3D");
    register_if_missing<Camera3D>("Camera3D");
    register_if_missing<Primitive3D>("Primitive3D");
    register_if_missing<Asset>("Asset");
    register_if_missing<Image>("Image");
    register_if_missing<Shader>("Shader");
    register_if_missing<Material>("Material");
    register_if_missing<Mesh>("Mesh");
}

ScriptClassInfo SilkRuntime::preprocess_script(const std::string& source,
                                                 const std::string& source_path) {
    ScriptClassInfo info;
    info.base_class = "Instance";
    info.source_path = source_path;

    std::istringstream input(source);
    std::string line;
    std::string output;
    int brace_depth = 0;

    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const std::string code_only = strip_line_comment(line);
        const std::string trimmed = trim(code_only);

        if (brace_depth == 0 && !trimmed.empty() && trimmed[0] == '@') {
            std::istringstream directive_stream(trimmed);
            std::string directive;
            std::string value;
            directive_stream >> directive >> value;

            if (directive == "@extends") {
                if (value.empty()) {
                    throw std::invalid_argument("Expected class name after @extends in " + source_path);
                }
                info.base_class = value;
                output.push_back('\n');
                continue;
            }
            if (directive == "@class_name") {
                if (value.empty()) {
                    throw std::invalid_argument("Expected class name after @class_name in " + source_path);
                }
                info.class_name = value;
                output.push_back('\n');
                continue;
            }
            throw std::invalid_argument("Unknown Loom directive '" + directive + "' in " + source_path);
        }

        if (brace_depth == 0) {
            std::string prop_name;
            std::string prop_type;
            std::string initializer;
            bool has_initializer = false;
            bool had_semicolon = false;

            if (parse_var_declaration(trimmed, prop_name, prop_type, initializer,
                                      has_initializer, had_semicolon)) {
                if (std::find(info.property_names.begin(), info.property_names.end(), prop_name) ==
                    info.property_names.end()) {
                    info.property_names.push_back(prop_name);
                }
                if (!prop_type.empty()) {
                    info.property_types.insert_or_assign(prop_name, prop_type);
                }

                output += "var " + prop_name + " = ";
                output += has_initializer ? initializer : default_literal_for_type(prop_type);
                if (had_semicolon) {
                    output.push_back(';');
                }
                output.push_back('\n');
                update_brace_depth(code_only, brace_depth);
                continue;
            }
        }

        output += line;
        output.push_back('\n');
        update_brace_depth(code_only, brace_depth);
    }

    info.preprocessed_source = std::move(output);
    return info;
}

const ScriptClassInfo& SilkRuntime::register_script(const std::string& source,
                                                    const std::string& source_path) {
    ScriptClassInfo info = preprocess_script(source, source_path);
    if (info.class_name.empty()) {
        throw std::invalid_argument("Script must declare @class_name: " + source_path);
    }
    if (!Instance::is_class_registered(info.base_class)) {
        throw std::invalid_argument(
            "Unknown base class '" + info.base_class + "' for script class '" + info.class_name + "'");
    }
    if (Instance::is_class_registered(info.class_name)) {
        throw std::runtime_error("Class is already registered: " + info.class_name);
    }

    const std::string registered_name = info.class_name;
    auto [it, inserted] = script_classes.emplace(registered_name, std::move(info));
    (void)inserted;

    auto weak_self = weak_from_this();
    Instance::register_class(registered_name, [weak_self, registered_name]() -> std::shared_ptr<Instance> {
        auto runtime = weak_self.lock();
        if (!runtime) {
            throw std::runtime_error("SilkRuntime has been destroyed");
        }
        return runtime->instantiate(registered_name);
    });

    return it->second;
}

const ScriptClassInfo& SilkRuntime::load_script(const std::string& filepath) {
    const std::string source = get_file_contents(filepath.c_str());
    return register_script(source, filepath);
}

void SilkRuntime::load_scripts_from_directory(const std::string& directory) {
    namespace fs = std::filesystem;
    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        return;
    }

    std::vector<ScriptClassInfo> pending;
    for (const auto& entry : fs::recursive_directory_iterator(directory)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".silk") {
            continue;
        }
        const std::string path = entry.path().string();
        const std::string source = get_file_contents(path.c_str());
        ScriptClassInfo info = preprocess_script(source, path);
        if (!info.class_name.empty()) {
            pending.push_back(std::move(info));
        }
    }

    // Resolve script inheritance chains iteratively.
    bool progress = true;
    while (!pending.empty() && progress) {
        progress = false;
        for (auto it = pending.begin(); it != pending.end();) {
            if (Instance::is_class_registered(it->base_class)) {
                const std::string path = it->source_path;
                const std::string source = get_file_contents(path.c_str());
                register_script(source, path);
                it = pending.erase(it);
                progress = true;
            } else {
                ++it;
            }
        }
    }

    if (!pending.empty()) {
        throw std::runtime_error(
            "Unresolved @extends base class '" + pending.front().base_class +
            "' for script '" + pending.front().class_name + "'");
    }
}

bool SilkRuntime::has_script_class(const std::string& class_name) const {
    return script_classes.find(class_name) != script_classes.end();
}

const ScriptClassInfo* SilkRuntime::get_script_class(const std::string& class_name) const {
    const auto it = script_classes.find(class_name);
    return it == script_classes.end() ? nullptr : &it->second;
}

void SilkRuntime::collect_inheritance_chain(const std::string& class_name,
                                            std::vector<const ScriptClassInfo*>& chain,
                                            std::string& root_native_base) const {
    const ScriptClassInfo* info = get_script_class(class_name);
    if (!info) {
        root_native_base = class_name;
        return;
    }
    collect_inheritance_chain(info->base_class, chain, root_native_base);
    chain.push_back(info);
}

std::shared_ptr<Instance> SilkRuntime::instantiate(const std::string& class_name) {
    if (!has_script_class(class_name)) {
        throw std::invalid_argument("Unknown scripted class: " + class_name);
    }

    std::vector<const ScriptClassInfo*> chain;
    std::string native_base;
    collect_inheritance_chain(class_name, chain, native_base);

    std::shared_ptr<Instance> instance = Instance::create(native_base);
    const std::string env_id = class_name + "#" + std::to_string(next_instance_id++);

    std::vector<std::string> all_prop_names;
    std::unordered_map<std::string, std::string> all_prop_types;
    std::string combined_source;

    if (dynamic_cast<Object*>(instance.get())) {
        combined_source += LOOM_OBJECT_WRAPPERS;
    }
    if (dynamic_cast<Object3D*>(instance.get())) {
        combined_source += LOOM_OBJECT3D_WRAPPERS;
    } else if (dynamic_cast<Object2D*>(instance.get())) {
        combined_source += LOOM_OBJECT2D_WRAPPERS;
    }

    for (const ScriptClassInfo* info : chain) {
        combined_source += info->preprocessed_source;
        combined_source.push_back('\n');
        for (const auto& prop : info->property_names) {
            if (std::find(all_prop_names.begin(), all_prop_names.end(), prop) ==
                all_prop_names.end()) {
                all_prop_names.push_back(prop);
            }
        }
        for (const auto& [k, v] : info->property_types) {
            all_prop_types.insert_or_assign(k, v);
        }
    }

    if (!silk_eval_script(vm, env_id.c_str(), combined_source.c_str())) {
        throw std::runtime_error(
            "Failed to initialize script class '" + class_name + "': " + get_last_error());
    }

    // Expose `self` as a UserData handle pointing to the native Instance.
    SilkValue* self_val = make_instance_value(instance.get());
    silk_set_script_variable(vm, env_id.c_str(), "self", self_val);
    silk_val_free(self_val);

    instance->attach_script(
        shared_from_this(),
        env_id,
        class_name,
        std::move(all_prop_names),
        std::move(all_prop_types));

    return instance;
}

SilkValue* SilkRuntime::to_silk_value(const PropertyValue& value) const {
    return property_to_silk_value(value);
}

std::string SilkRuntime::query_value_type(const std::string&, const SilkValue* value) const {
    return query_type_in_vm(vm, value);
}

PropertyValue SilkRuntime::from_silk_value(const Instance& instance,
                                           const std::string& prop_name_hint,
                                           const SilkValue* value) const {
    if (!value) {
        return PropertyValue{};
    }

    const std::string type_name = query_value_type(instance.get_script_env_id(), value);
    if (type_name == "Int") {
        return static_cast<int>(silk_val_as_int(value));
    }
    if (type_name == "Float") {
        return silk_val_as_float(value);
    }
    if (type_name == "Bool") {
        return silk_val_as_bool(value) != 0;
    }
    if (type_name == "String") {
        return read_silk_string(value);
    }
    if (type_name == "UserData" && !prop_name_hint.empty()) {
        const auto it = instance.script_object_refs.find(prop_name_hint);
        if (it != instance.script_object_refs.end()) {
            return it->second;
        }
    }
    return PropertyValue{};
}

PropertyValue SilkRuntime::get_variable(const Instance& instance, const std::string& name) const {
    if (!instance.has_script()) {
        return PropertyValue{};
    }
    SilkValue* val = silk_get_script_variable(vm, instance.get_script_env_id().c_str(), name.c_str());
    if (!val) {
        return PropertyValue{};
    }
    PropertyValue result = from_silk_value(instance, name, val);
    silk_val_free(val);
    return result;
}

void SilkRuntime::set_variable(Instance& instance, const std::string& name, const PropertyValue& value) {
    if (!instance.has_script()) {
        return;
    }
    SilkValue* val = to_silk_value(value);
    silk_set_script_variable(vm, instance.get_script_env_id().c_str(), name.c_str(), val);
    silk_val_free(val);
}

bool SilkRuntime::has_function(const Instance& instance, const std::string& fn_name) const {
    if (!instance.has_script()) {
        return false;
    }
    SilkValue* fn = silk_get_script_variable(vm, instance.get_script_env_id().c_str(), fn_name.c_str());
    if (!fn) {
        return false;
    }
    const std::string t = query_value_type(instance.get_script_env_id(), fn);
    silk_val_free(fn);
    return t == "Function" || t == "NativeFunction";
}

PropertyValue SilkRuntime::call_function(Instance& instance,
                                         const std::string& fn_name,
                                         const std::vector<PropertyValue>& args) {
    if (!instance.has_script() || !has_function(instance, fn_name)) {
        return PropertyValue{};
    }

    std::vector<SilkValue*> owned_args;
    std::vector<const SilkValue*> arg_ptrs;
    owned_args.reserve(args.size());
    arg_ptrs.reserve(args.size());

    for (const auto& arg : args) {
        SilkValue* sv = to_silk_value(arg);
        owned_args.push_back(sv);
        arg_ptrs.push_back(sv);
    }

    SilkValue* result_val = nullptr;
    const bool ok = silk_call_script_fn(
        vm,
        instance.get_script_env_id().c_str(),
        fn_name.c_str(),
        arg_ptrs.empty() ? nullptr : arg_ptrs.data(),
        arg_ptrs.size(),
        &result_val);

    for (SilkValue* sv : owned_args) {
        silk_val_free(sv);
    }

    if (!ok) {
        if (result_val) silk_val_free(result_val);
        return PropertyValue{};
    }

    PropertyValue result = from_silk_value(instance, "", result_val);
    if (result_val) {
        silk_val_free(result_val);
    }
    return result;
}

std::string SilkRuntime::get_last_error() const {
    char buf[1024] = {};
    const std::size_t len = silk_get_last_error_copy(vm, buf, sizeof(buf));
    return std::string(buf, len);
}
