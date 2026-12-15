#include "silk_runtime.h"

#include "../../instance/asset/asset.h"
#include "../../instance/instance.h"
#include "../../instance/object/object.h"
#include "../../instance/object/object_2d/camera_2d.h"
#include "../../instance/object/object_2d/object_2d.h"
#include "../../instance/object/object_3d/camera_3d.h"
#include "../../instance/object/object_3d/object_3d.h"
#include "../../instance/object/object_3d/primitive_3d.h"
#include "../../utils.h"

#include <mutex>
#include <stdexcept>
#include <utility>

namespace {
constexpr size_t TYPE_INSTANCE = 1;
constexpr size_t TYPE_VEC2 = 2;
constexpr size_t TYPE_VEC3 = 3;
constexpr size_t TYPE_VEC4 = 4;

constexpr const char* INTERNAL_SCRIPT_ID = "__loom_internal";
constexpr const char* INTERNAL_LIST_SCRIPT_ID = "__loom_internal_list";

struct SilkInstanceBox {
    std::shared_ptr<ScriptInstanceRef> ref;
    std::shared_ptr<Instance> owned;
};

struct CollectorState {
    std::vector<std::pair<std::string, Property>> map_entries;
    std::vector<float> list_numbers;
    bool list_valid = true;
    SilkRuntime* runtime = nullptr;
};

std::mutex& registry_mutex() {
    static std::mutex m;
    return m;
}

std::unordered_map<SilkVM*, SilkRuntime*>& vm_registry() {
    static std::unordered_map<SilkVM*, SilkRuntime*> registry;
    return registry;
}

std::unordered_map<SilkVM*, CollectorState*>& collector_registry() {
    static std::unordered_map<SilkVM*, CollectorState*> registry;
    return registry;
}

SilkRuntime* runtime_for_vm(SilkVM* vm) {
    std::lock_guard<std::mutex> lock(registry_mutex());
    const auto it = vm_registry().find(vm);
    return it == vm_registry().end() ? nullptr : it->second;
}

CollectorState* collector_for_vm(SilkVM* vm) {
    std::lock_guard<std::mutex> lock(registry_mutex());
    const auto it = collector_registry().find(vm);
    return it == collector_registry().end() ? nullptr : it->second;
}

struct ScopedCollector {
    SilkVM* vm;
    CollectorState* prev;
    CollectorState state;

    ScopedCollector(SilkVM* vm_in, SilkRuntime* rt) : vm(vm_in), prev(nullptr) {
        state.runtime = rt;
        std::lock_guard<std::mutex> lock(registry_mutex());
        auto& reg = collector_registry();
        const auto it = reg.find(vm);
        if (it != reg.end()) {
            prev = it->second;
        }
        reg[vm] = &state;
    }

    ~ScopedCollector() {
        std::lock_guard<std::mutex> lock(registry_mutex());
        auto& reg = collector_registry();
        if (prev) {
            reg[vm] = prev;
        } else {
            reg.erase(vm);
        }
    }
};

std::string read_silk_string(const SilkValue* val) {
    size_t capacity = 256;
    while (true) {
        std::string buffer(capacity, '\0');
        const size_t copied = silk_val_as_string_copy(val, buffer.data(), capacity);
        if (copied + 1 < capacity) {
            buffer.resize(copied);
            return buffer;
        }
        capacity *= 2;
    }
}

void destroy_instance_box(void* ptr) {
    delete static_cast<SilkInstanceBox*>(ptr);
}

template <typename T>
void destroy_value(void* ptr) {
    delete static_cast<T*>(ptr);
}

SilkInstanceBox* unwrap_instance_box(const SilkValue* val) {
    return static_cast<SilkInstanceBox*>(silk_val_as_userdata(val, TYPE_INSTANCE));
}

Instance* unwrap_instance(const SilkValue* val) {
    auto* box = unwrap_instance_box(val);
    if (!box || !box->ref) {
        return nullptr;
    }
    return box->ref->instance;
}

std::optional<glm::vec2> read_vec2(SilkRuntime* rt, const SilkValue* val);
std::optional<glm::vec3> read_vec3(SilkRuntime* rt, const SilkValue* val);
} // namespace

struct SilkRuntimeNativeBridge {
    static std::string value_type(const SilkRuntime* rt, const SilkValue* val) {
        return rt->value_type(val);
    }

    static std::optional<Property> silk_to_property(
        const SilkRuntime* rt,
        const SilkValue* val,
        const Property* hint = nullptr) {
        return rt->silk_to_property(val, hint);
    }

    static SilkValue* property_to_silk(const SilkRuntime* rt, const Property& prop) {
        return rt->property_to_silk(prop);
    }

    static SilkValue* make_instance_userdata(
        const SilkRuntime* rt,
        std::shared_ptr<ScriptInstanceRef> ref,
        std::shared_ptr<Instance> owned = nullptr) {
        return rt->make_instance_userdata(std::move(ref), std::move(owned));
    }

    static std::string last_error(const SilkRuntime* rt) {
        return rt->last_error();
    }

    static std::vector<float> read_list_numbers(const SilkRuntime* rt, const SilkValue* list_val, bool& valid) {
        valid = false;
        ScopedCollector guard(rt->helper_vm, const_cast<SilkRuntime*>(rt));
        const SilkValue* args[] = { list_val };
        SilkValue* res = nullptr;
        if (!silk_call_script_fn(rt->helper_vm, INTERNAL_LIST_SCRIPT_ID, "loom_iter_list", args, 1, &res)) {
            return {};
        }
        silk_val_free(res);
        valid = guard.state.list_valid;
        return guard.state.list_numbers;
    }
};

namespace {
std::optional<glm::vec2> read_vec2(SilkRuntime* rt, const SilkValue* val) {
    if (const auto* v = static_cast<const glm::vec2*>(silk_val_as_userdata(val, TYPE_VEC2))) {
        return *v;
    }
    if (rt && SilkRuntimeNativeBridge::value_type(rt, val) == "List") {
        bool valid = false;
        auto nums = SilkRuntimeNativeBridge::read_list_numbers(rt, val, valid);
        if (valid && nums.size() == 2) {
            return glm::vec2(nums[0], nums[1]);
        }
    }
    return std::nullopt;
}

std::optional<glm::vec3> read_vec3(SilkRuntime* rt, const SilkValue* val) {
    if (const auto* v = static_cast<const glm::vec3*>(silk_val_as_userdata(val, TYPE_VEC3))) {
        return *v;
    }
    if (rt && SilkRuntimeNativeBridge::value_type(rt, val) == "List") {
        bool valid = false;
        auto nums = SilkRuntimeNativeBridge::read_list_numbers(rt, val, valid);
        if (valid && nums.size() == 3) {
            return glm::vec3(nums[0], nums[1], nums[2]);
        }
    }
    return std::nullopt;
}

SilkValue* cb_collect_kv(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* state = collector_for_vm(vm);
    if (!state || !state->runtime || argc < 3) {
        return silk_val_new_null();
    }
    const std::string key = read_silk_string(argv[0]);
    const std::string vtype = read_silk_string(argv[1]);
    std::optional<Property> prop;
    if (vtype == "Int") {
        prop = Property(static_cast<int>(silk_val_as_int(argv[2])));
    } else if (vtype == "Float") {
        prop = Property(silk_val_as_float(argv[2]));
    } else if (vtype == "Bool") {
        prop = Property(silk_val_as_bool(argv[2]) != 0);
    } else if (vtype == "String") {
        prop = Property(read_silk_string(argv[2]));
    } else if (vtype == "UserData") {
        if (const auto* v2 = static_cast<const glm::vec2*>(silk_val_as_userdata(argv[2], TYPE_VEC2))) {
            prop = Property(*v2);
        } else if (const auto* v3 = static_cast<const glm::vec3*>(silk_val_as_userdata(argv[2], TYPE_VEC3))) {
            prop = Property(*v3);
        } else if (const auto* v4 = static_cast<const glm::vec4*>(silk_val_as_userdata(argv[2], TYPE_VEC4))) {
            prop = Property(*v4);
        }
    }
    if (prop.has_value()) {
        state->map_entries.emplace_back(key, std::move(*prop));
    }
    return silk_val_new_null();
}

SilkValue* cb_collect_list_item(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* state = collector_for_vm(vm);
    if (!state || argc < 2) {
        return silk_val_new_null();
    }
    const std::string t = read_silk_string(argv[0]);
    if (t == "Int" || t == "Float") {
        state->list_numbers.push_back(silk_val_as_float(argv[1]));
    } else {
        state->list_valid = false;
    }
    return silk_val_new_null();
}

SilkValue* cb_vec2_new(SilkVM*, size_t argc, const SilkValue* const* argv) {
    glm::vec2 v(0.0f);
    if (argc == 1) {
        v = glm::vec2(silk_val_as_float(argv[0]));
    } else if (argc >= 2) {
        v = glm::vec2(silk_val_as_float(argv[0]), silk_val_as_float(argv[1]));
    }
    return silk_val_new_userdata(new glm::vec2(v), TYPE_VEC2, destroy_value<glm::vec2>);
}

SilkValue* cb_vec3_new(SilkVM*, size_t argc, const SilkValue* const* argv) {
    glm::vec3 v(0.0f);
    if (argc == 1) {
        v = glm::vec3(silk_val_as_float(argv[0]));
    } else if (argc == 2) {
        v = glm::vec3(silk_val_as_float(argv[0]), silk_val_as_float(argv[1]), 0.0f);
    } else if (argc >= 3) {
        v = glm::vec3(
            silk_val_as_float(argv[0]),
            silk_val_as_float(argv[1]),
            silk_val_as_float(argv[2]));
    }
    return silk_val_new_userdata(new glm::vec3(v), TYPE_VEC3, destroy_value<glm::vec3>);
}

SilkValue* cb_vec4_new(SilkVM*, size_t argc, const SilkValue* const* argv) {
    glm::vec4 v(0.0f);
    if (argc == 1) {
        v = glm::vec4(silk_val_as_float(argv[0]));
    } else if (argc >= 4) {
        v = glm::vec4(
            silk_val_as_float(argv[0]),
            silk_val_as_float(argv[1]),
            silk_val_as_float(argv[2]),
            silk_val_as_float(argv[3]));
    }
    return silk_val_new_userdata(new glm::vec4(v), TYPE_VEC4, destroy_value<glm::vec4>);
}

template <typename VecT, size_t TypeId, int Component>
SilkValue* cb_vec_component(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* v = argc >= 1 ? static_cast<VecT*>(silk_val_as_userdata(argv[0], TypeId)) : nullptr;
    if (!v) {
        return silk_val_new_null();
    }
    if (argc >= 2) {
        (*v)[Component] = silk_val_as_float(argv[1]);
    }
    return silk_val_new_float((*v)[Component]);
}

template <typename VecT, size_t TypeId, int Dim>
SilkValue* cb_vec_to_list(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* v = argc >= 1 ? static_cast<VecT*>(silk_val_as_userdata(argv[0], TypeId)) : nullptr;
    if (!v) {
        return silk_val_new_null();
    }
    SilkValue* list = nullptr;
    if (!silk_call_script_fn(vm, INTERNAL_SCRIPT_ID, "loom_new_list", nullptr, 0, &list)) {
        return silk_val_new_null();
    }
    for (int i = 0; i < Dim; ++i) {
        SilkValue* item = silk_val_new_float((*v)[i]);
        const SilkValue* args[] = { list, item };
        SilkValue* next = nullptr;
        const bool ok = silk_call_script_fn(vm, INTERNAL_LIST_SCRIPT_ID, "loom_list_push", args, 2, &next);
        silk_val_free(item);
        silk_val_free(list);
        if (!ok) {
            return silk_val_new_null();
        }
        list = next;
    }
    return list;
}

SilkValue* cb_create_instance(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    if (!rt || argc < 1 || SilkRuntimeNativeBridge::value_type(rt, argv[0]) != "String") {
        return silk_val_new_null();
    }
    const std::string class_name = read_silk_string(argv[0]);
    std::shared_ptr<Instance> created;
    try {
        if (class_name == "Object") {
            created = std::make_shared<Object>();
        } else if (class_name == "Object2D") {
            created = std::make_shared<Object2D>();
        } else if (class_name == "Object3D") {
            created = std::make_shared<Object3D>();
        } else if (class_name == "Primitive3D") {
            created = std::make_shared<Primitive3D>(Primitive3D::Type::Cube);
        } else if (class_name == "Camera2D") {
            created = std::make_shared<Camera2D>();
        } else if (class_name == "Camera3D") {
            created = std::make_shared<Camera3D>();
        } else if (class_name == "Asset") {
            created = std::make_shared<Asset>();
        } else {
            created = Instance::create(class_name);
        }
    } catch (const std::exception& e) {
        print_error("Silk", std::string("create_instance failed: ") + e.what());
        return silk_val_new_null();
    }
    return SilkRuntimeNativeBridge::make_instance_userdata(rt, created->script_reference(), created);
}

SilkValue* cb_inst_get(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_null();
    }
    const std::string prop_id = read_silk_string(argv[1]);
    try {
        auto prop = inst->get_mut(prop_id);
        if (!prop) {
            return silk_val_new_null();
        }
        return SilkRuntimeNativeBridge::property_to_silk(rt, *prop);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("instance.get error: ") + e.what());
        return silk_val_new_null();
    }
}

SilkValue* cb_inst_set(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 3 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_bool(0);
    }
    const std::string prop_id = read_silk_string(argv[1]);
    const Property* hint = nullptr;
    std::shared_ptr<Property> existing;
    if (inst->has_property(prop_id)) {
        existing = inst->get_stored_property(prop_id);
        hint = existing.get();
    }
    auto converted = SilkRuntimeNativeBridge::silk_to_property(rt, argv[2], hint);
    if (!converted.has_value()) {
        print_error("Silk", "Unsupported property value type for '" + prop_id + "'");
        return silk_val_new_bool(0);
    }
    inst->set(prop_id, std::make_shared<Property>(std::move(*converted)));
    return silk_val_new_bool(1);
}

SilkValue* cb_inst_add_property(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 3 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_bool(0);
    }
    const std::string prop_id = read_silk_string(argv[1]);
    auto converted = SilkRuntimeNativeBridge::silk_to_property(rt, argv[2]);
    if (!converted.has_value()) {
        print_error("Silk", "Unsupported default value type for add_property('" + prop_id + "')");
        return silk_val_new_bool(0);
    }
    try {
        return silk_val_new_bool(inst->add_property(prop_id, std::move(*converted)) ? 1 : 0);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("add_property error: ") + e.what());
        return silk_val_new_bool(0);
    }
}

SilkValue* cb_inst_has_property(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_bool(0);
    }
    const std::string prop_id = read_silk_string(argv[1]);
    return silk_val_new_bool(inst->has_property(prop_id) ? 1 : 0);
}

SilkValue* cb_inst_remove_property(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_bool(0);
    }
    const std::string prop_id = read_silk_string(argv[1]);
    try {
        return silk_val_new_bool(inst->remove_property(prop_id) ? 1 : 0);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("remove_property error: ") + e.what());
        return silk_val_new_bool(0);
    }
}

SilkValue* cb_inst_get_properties(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst) {
        return silk_val_new_null();
    }
    SilkValue* map_val = nullptr;
    if (!silk_call_script_fn(vm, INTERNAL_SCRIPT_ID, "loom_new_map", nullptr, 0, &map_val)) {
        return silk_val_new_null();
    }
    const auto props = inst->get_properties_mut();
    for (const auto& [key, prop] : props) {
        if (!prop) {
            continue;
        }
        SilkValue* k = silk_val_new_string(key.c_str());
        SilkValue* v = SilkRuntimeNativeBridge::property_to_silk(rt, *prop);
        const SilkValue* args[] = { map_val, k, v };
        SilkValue* next = nullptr;
        const bool ok = silk_call_script_fn(vm, INTERNAL_SCRIPT_ID, "loom_map_set", args, 3, &next);
        silk_val_free(k);
        silk_val_free(v);
        silk_val_free(map_val);
        if (!ok) {
            return silk_val_new_null();
        }
        map_val = next;
    }
    return map_val;
}

SilkValue* cb_inst_get_class_name(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_null();
    }
    return silk_val_new_string(inst->get_class_name().c_str());
}

SilkValue* cb_inst_save(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_bool(0);
    }
    try {
        inst->save();
        return silk_val_new_bool(1);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("instance.save error: ") + e.what());
        return silk_val_new_bool(0);
    }
}

SilkValue* cb_inst_load(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!inst) {
        return silk_val_new_bool(0);
    }
    try {
        inst->load();
        return silk_val_new_bool(1);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("instance.load error: ") + e.what());
        return silk_val_new_bool(0);
    }
}

SilkValue* cb_inst_has_script(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    return silk_val_new_bool((inst && inst->has_script()) ? 1 : 0);
}

SilkValue* cb_inst_call(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_null();
    }
    if (!inst->has_script()) {
        return silk_val_new_null();
    }
    const std::string fn_name = read_silk_string(argv[1]);
    SilkValue* result = nullptr;
    if (!silk_call_script_fn(
            vm,
            inst->script_binding().script_id.c_str(),
            fn_name.c_str(),
            argc > 2 ? &argv[2] : nullptr,
            argc - 2,
            &result)) {
        print_error("Silk", "Error calling '" + fn_name + "': " + SilkRuntimeNativeBridge::last_error(rt));
        return silk_val_new_null();
    }
    return result ? result : silk_val_new_null();
}

SilkValue* cb_obj_add_child(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* parent_inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    auto* child_box = argc >= 2 ? unwrap_instance_box(argv[1]) : nullptr;
    auto* parent_obj = dynamic_cast<Object*>(parent_inst);
    auto* child_obj = (child_box && child_box->ref) ? dynamic_cast<Object*>(child_box->ref->instance) : nullptr;
    if (!parent_obj || !child_obj) {
        return silk_val_new_bool(0);
    }
    try {
        auto child_sp = child_obj->weak_from_this().lock();
        if (!child_sp && child_box->owned) {
            child_sp = std::dynamic_pointer_cast<Object>(child_box->owned);
        }
        if (!child_sp) {
            return silk_val_new_bool(0);
        }
        parent_obj->add_child(child_sp);
        return silk_val_new_bool(1);
    } catch (const std::exception& e) {
        print_error("Silk", std::string("add_child error: ") + e.what());
        return silk_val_new_bool(0);
    }
}

SilkValue* cb_obj_get_child(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!rt || !obj || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_null();
    }
    const std::string name = read_silk_string(argv[1]);
    try {
        auto child = obj->get_child(name);
        if (!child) {
            return silk_val_new_null();
        }
        return SilkRuntimeNativeBridge::make_instance_userdata(rt, child->script_reference());
    } catch (const std::exception& e) {
        print_error("Silk", std::string("get_child error: ") + e.what());
        return silk_val_new_null();
    }
}

SilkValue* cb_obj_get_children(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!rt || !obj) {
        return silk_val_new_null();
    }
    SilkValue* list = nullptr;
    if (!silk_call_script_fn(vm, INTERNAL_SCRIPT_ID, "loom_new_list", nullptr, 0, &list)) {
        return silk_val_new_null();
    }
    for (const auto& child : obj->get_children()) {
        if (!child) {
            continue;
        }
        SilkValue* child_ud = SilkRuntimeNativeBridge::make_instance_userdata(rt, child->script_reference());
        const SilkValue* args[] = { list, child_ud };
        SilkValue* next = nullptr;
        const bool ok = silk_call_script_fn(vm, INTERNAL_LIST_SCRIPT_ID, "loom_list_push", args, 2, &next);
        silk_val_free(child_ud);
        silk_val_free(list);
        if (!ok) {
            return silk_val_new_null();
        }
        list = next;
    }
    return list;
}

SilkValue* cb_obj_remove_child(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!rt || !obj || argc < 2 || SilkRuntimeNativeBridge::value_type(rt, argv[1]) != "String") {
        return silk_val_new_null();
    }
    obj->remove_child(read_silk_string(argv[1]));
    return silk_val_new_null();
}

SilkValue* cb_obj_get_parent(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (!rt || !obj) {
        return silk_val_new_null();
    }
    auto parent = obj->get_parent();
    if (!parent) {
        return silk_val_new_null();
    }
    return SilkRuntimeNativeBridge::make_instance_userdata(rt, parent->script_reference());
}

SilkValue* cb_obj_free(SilkVM*, size_t argc, const SilkValue* const* argv) {
    auto* obj = argc >= 1 ? dynamic_cast<Object*>(unwrap_instance(argv[0])) : nullptr;
    if (obj) {
        obj->free();
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_translate(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* cam3 = dynamic_cast<Camera3D*>(inst)) {
        if (auto v = read_vec3(rt, argv[1])) {
            cam3->translate(*v);
        }
    } else if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(rt, argv[1])) {
            obj3->translate(*v);
        }
    } else if (auto* cam2 = dynamic_cast<Camera2D*>(inst)) {
        if (auto v = read_vec2(rt, argv[1])) {
            cam2->translate(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(rt, argv[1])) {
            obj2->translate(*v);
        }
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_rotate(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2) {
        return silk_val_new_null();
    }
    const float degrees = silk_val_as_float(argv[1]);
    if (auto* cam3 = dynamic_cast<Camera3D*>(inst)) {
        if (argc >= 3) {
            if (auto axis = read_vec3(rt, argv[2])) {
                cam3->rotate(degrees, *axis);
            }
        }
    } else if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (argc >= 3) {
            if (auto axis = read_vec3(rt, argv[2])) {
                obj3->rotate(degrees, *axis);
            }
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        obj2->rotate(degrees);
    }
    return silk_val_new_null();
}

SilkValue* cb_obj_scale(SilkVM* vm, size_t argc, const SilkValue* const* argv) {
    auto* rt = runtime_for_vm(vm);
    auto* inst = argc >= 1 ? unwrap_instance(argv[0]) : nullptr;
    if (!rt || !inst || argc < 2) {
        return silk_val_new_null();
    }
    if (auto* obj3 = dynamic_cast<Object3D*>(inst)) {
        if (auto v = read_vec3(rt, argv[1])) {
            obj3->scale(*v);
        }
    } else if (auto* obj2 = dynamic_cast<Object2D*>(inst)) {
        if (auto v = read_vec2(rt, argv[1])) {
            obj2->scale(*v);
        }
    }
    return silk_val_new_null();
}
} // namespace

SilkRuntime::SilkRuntime() {
    vm = silk_new();
    helper_vm = silk_new();
    if (!vm || !helper_vm) {
        if (helper_vm) silk_free(helper_vm);
        if (vm) silk_free(vm);
        vm = nullptr;
        helper_vm = nullptr;
        throw std::runtime_error("Failed to create Silk VM");
    }
    {
        std::lock_guard<std::mutex> lock(registry_mutex());
        vm_registry()[vm] = this;
        vm_registry()[helper_vm] = this;
    }
    silk_add_module_path(vm, ".");
    register_builtins();
}

SilkRuntime::~SilkRuntime() {
    if (helper_vm) {
        {
            std::lock_guard<std::mutex> lock(registry_mutex());
            vm_registry().erase(helper_vm);
            collector_registry().erase(helper_vm);
        }
        silk_free(helper_vm);
        helper_vm = nullptr;
    }
    if (vm) {
        {
            std::lock_guard<std::mutex> lock(registry_mutex());
            vm_registry().erase(vm);
            collector_registry().erase(vm);
        }
        silk_free(vm);
        vm = nullptr;
    }
}

std::shared_ptr<SilkRuntime> SilkRuntime::global() {
    static std::shared_ptr<SilkRuntime> instance = std::make_shared<SilkRuntime>();
    return instance;
}

void SilkRuntime::register_builtins() {
    silk_register_c_fn(helper_vm, "__loom_collect_kv", cb_collect_kv, "Internal map collector");
    silk_register_c_fn(helper_vm, "__loom_collect_list_item", cb_collect_list_item, "Internal list collector");

    if (!silk_eval_script(helper_vm, INTERNAL_SCRIPT_ID, R"(
        import map;
        func loom_type(v) { return type(v); }
        func loom_iter_map(m) {
            if (type(m) == "Map") {
                for k in keys(m) {
                    if (type(k) == "String") {
                        var v = get(m, k);
                        __loom_collect_kv(k, type(v), v);
                    }
                }
            }
        }
    )")) {
        throw std::runtime_error("Failed to initialize Silk helper VM");
    }

    if (!silk_eval_script(helper_vm, INTERNAL_LIST_SCRIPT_ID, R"(
        import list;
        func loom_iter_list(l) {
            if (type(l) == "List") {
                for item in l {
                    __loom_collect_list_item(type(item), item);
                }
            }
        }
    )")) {
        throw std::runtime_error("Failed to initialize Silk list helper VM");
    }

    if (!silk_eval_script(vm, INTERNAL_SCRIPT_ID, R"(
        import map;
        func loom_new_map() { return {}; }
        func loom_map_set(m, k, v) { m[k] = v; return m; }
        func loom_new_list() { return []; }
    )")) {
        throw std::runtime_error("Failed to initialize Silk internal helpers: " + last_error());
    }

    if (!silk_eval_script(vm, INTERNAL_LIST_SCRIPT_ID, R"(
        import list;
        func loom_list_push(l, v) { push(l, v); return l; }
    )")) {
        throw std::runtime_error("Failed to initialize Silk list helpers: " + last_error());
    }

    silk_register_c_fn(vm, "vec2", cb_vec2_new, "Construct a 2D vector");
    silk_register_c_fn(vm, "vec3", cb_vec3_new, "Construct a 3D vector");
    silk_register_c_fn(vm, "vec4", cb_vec4_new, "Construct a 4D vector");
    silk_register_c_fn(vm, "create_instance", cb_create_instance, "Create an Instance subclass by class name");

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

    silk_register_userdata_method(vm, TYPE_INSTANCE, "get", cb_inst_get, "Get a property value");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "set", cb_inst_set, "Set a property value");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "add_property", cb_inst_add_property, "Add a property if absent");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "has_property", cb_inst_has_property, "Check whether a property exists");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "remove_property", cb_inst_remove_property, "Remove a custom property");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "get_properties", cb_inst_get_properties, "Get all properties as a Map");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "get_class_name", cb_inst_get_class_name, "Get the instance class name");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "save", cb_inst_save, "Save the instance to filepath");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "load", cb_inst_load, "Load the instance from filepath");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "has_script", cb_inst_has_script, "Check if instance has an active script");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "call", cb_inst_call, "Call a function on the instance script");

    silk_register_userdata_method(vm, TYPE_INSTANCE, "add_child", cb_obj_add_child, "Add a child Object");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "get_child", cb_obj_get_child, "Find a child Object by name");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "get_children", cb_obj_get_children, "Get all child Objects");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "remove_child", cb_obj_remove_child, "Remove a child Object by name");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "get_parent", cb_obj_get_parent, "Get the parent Object");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "free", cb_obj_free, "Free this Object");

    silk_register_userdata_method(vm, TYPE_INSTANCE, "translate", cb_obj_translate, "Translate Object2D/Object3D");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "rotate", cb_obj_rotate, "Rotate Object2D/Object3D");
    silk_register_userdata_method(vm, TYPE_INSTANCE, "scale", cb_obj_scale, "Scale Object2D/Object3D");
}

std::string SilkRuntime::last_error() const {
    char buf[1024] = {};
    const size_t len = silk_get_last_error_copy(vm, buf, sizeof(buf) - 1);
    buf[len] = '\0';
    return std::string(buf, len);
}

std::string SilkRuntime::value_type(const SilkValue* val) const {
    if (!val) {
        return "Null";
    }
    const SilkValue* args[] = { val };
    SilkValue* res = nullptr;
    if (!silk_call_script_fn(helper_vm, INTERNAL_SCRIPT_ID, "loom_type", args, 1, &res)) {
        return "Null";
    }
    char buf[64] = {};
    const size_t len = silk_val_as_string_copy(res, buf, sizeof(buf) - 1);
    buf[len] = '\0';
    silk_val_free(res);
    return std::string(buf, len);
}

SilkValue* SilkRuntime::property_to_silk(const Property& prop) const {
    return std::visit([](const auto& value) -> SilkValue* {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, int>) {
            return silk_val_new_int(static_cast<int32_t>(value));
        } else if constexpr (std::is_same_v<T, float>) {
            return silk_val_new_float(value);
        } else if constexpr (std::is_same_v<T, bool>) {
            return silk_val_new_bool(value ? 1 : 0);
        } else if constexpr (std::is_same_v<T, std::string>) {
            return silk_val_new_string(value.c_str());
        } else if constexpr (std::is_same_v<T, glm::vec2>) {
            return silk_val_new_userdata(new glm::vec2(value), TYPE_VEC2, destroy_value<glm::vec2>);
        } else if constexpr (std::is_same_v<T, glm::vec3>) {
            return silk_val_new_userdata(new glm::vec3(value), TYPE_VEC3, destroy_value<glm::vec3>);
        } else if constexpr (std::is_same_v<T, glm::vec4>) {
            return silk_val_new_userdata(new glm::vec4(value), TYPE_VEC4, destroy_value<glm::vec4>);
        }
    }, prop);
}

std::optional<Property> SilkRuntime::silk_to_property(
    const SilkValue* val,
    const Property* existing_hint) const {
    if (!val) {
        return std::nullopt;
    }

    if (const auto* v2 = static_cast<const glm::vec2*>(silk_val_as_userdata(val, TYPE_VEC2))) {
        return Property(*v2);
    }
    if (const auto* v3 = static_cast<const glm::vec3*>(silk_val_as_userdata(val, TYPE_VEC3))) {
        return Property(*v3);
    }
    if (const auto* v4 = static_cast<const glm::vec4*>(silk_val_as_userdata(val, TYPE_VEC4))) {
        return Property(*v4);
    }

    const std::string t = value_type(val);
    if (t == "Null") {
        return std::nullopt;
    }
    if (t == "Int") {
        if (existing_hint && std::holds_alternative<float>(*existing_hint)) {
            return Property(static_cast<float>(silk_val_as_int(val)));
        }
        return Property(static_cast<int>(silk_val_as_int(val)));
    }
    if (t == "Float") {
        return Property(silk_val_as_float(val));
    }
    if (t == "Bool") {
        return Property(silk_val_as_bool(val) != 0);
    }
    if (t == "String") {
        return Property(read_silk_string(val));
    }
    if (t == "List") {
        bool valid = false;
        const auto nums = SilkRuntimeNativeBridge::read_list_numbers(this, val, valid);
        if (valid) {
            if (nums.size() == 2) {
                return Property(glm::vec2(nums[0], nums[1]));
            }
            if (nums.size() == 3) {
                return Property(glm::vec3(nums[0], nums[1], nums[2]));
            }
            if (nums.size() == 4) {
                return Property(glm::vec4(nums[0], nums[1], nums[2], nums[3]));
            }
        }
    }
    return std::nullopt;
}

SilkValue* SilkRuntime::make_instance_userdata(
    std::shared_ptr<ScriptInstanceRef> ref,
    std::shared_ptr<Instance> owned) const {
    auto* box = new SilkInstanceBox{std::move(ref), std::move(owned)};
    return silk_val_new_userdata(box, TYPE_INSTANCE, destroy_instance_box);
}

bool SilkRuntime::has_script_function(
    const InstanceScriptBinding& binding,
    const std::string& fn_name) const {
    if (!binding.active || binding.script_id.empty()) {
        return false;
    }
    SilkValue* fn = silk_get_script_variable(vm, binding.script_id.c_str(), fn_name.c_str());
    if (!fn) {
        return false;
    }
    const bool is_fn = (value_type(fn) == "Function");
    silk_val_free(fn);
    return is_fn;
}

bool SilkRuntime::bind_script(
    std::shared_ptr<ScriptInstanceRef> ref,
    InstanceScriptBinding& binding,
    const std::string& source,
    std::string& out_error) {
    InstanceScriptBinding next_binding;
    next_binding.script_id = "__loom_inst_" + std::to_string(next_script_id++);

    if (!silk_eval_script(vm, next_binding.script_id.c_str(), "var self = null;")) {
        out_error = last_error();
        return false;
    }

    SilkValue* self_ud = make_instance_userdata(std::move(ref));
    const bool set_self = silk_set_script_variable(vm, next_binding.script_id.c_str(), "self", self_ud);
    silk_val_free(self_ud);
    if (!set_self) {
        out_error = last_error();
        return false;
    }

    // Expose binding before evaluating top-level script code? No, top-level code runs during eval,
    // while `self` is already valid for `self.add_property(...)` etc.
    if (!silk_eval_script(vm, next_binding.script_id.c_str(), source.c_str())) {
        out_error = last_error();
        return false;
    }

    next_binding.active = true;
    next_binding.has_on_set_property = has_script_function(next_binding, "on_set_property");
    next_binding.has_on_get_property = has_script_function(next_binding, "on_get_property");
    next_binding.has_on_property_collection = has_script_function(next_binding, "on_property_collection");
    next_binding.has_on_ready = has_script_function(next_binding, "on_ready");
    next_binding.has_on_update = has_script_function(next_binding, "on_update");
    next_binding.has_on_draw = has_script_function(next_binding, "on_draw");
    next_binding.has_on_free = has_script_function(next_binding, "on_free");

    binding = std::move(next_binding);
    return true;
}

void SilkRuntime::unbind_script(InstanceScriptBinding& binding) {
    binding = InstanceScriptBinding{};
}

bool SilkRuntime::call_on_set_property(
    const InstanceScriptBinding& binding,
    const std::string& property_id,
    const Property& value,
    bool& handled_by_return) {
    handled_by_return = false;
    if (!binding.active || !binding.has_on_set_property) {
        return true;
    }

    SilkValue* key_val = silk_val_new_string(property_id.c_str());
    SilkValue* prop_val = property_to_silk(value);
    const SilkValue* args[] = { key_val, prop_val };
    SilkValue* res = nullptr;
    const bool ok = silk_call_script_fn(vm, binding.script_id.c_str(), "on_set_property", args, 2, &res);
    silk_val_free(key_val);
    silk_val_free(prop_val);

    if (!ok) {
        print_error("Silk", "on_set_property error: " + last_error());
        return false;
    }

    if (res) {
        if (value_type(res) == "Bool") {
            handled_by_return = true;
        }
        silk_val_free(res);
    }
    return true;
}

std::optional<Property> SilkRuntime::call_on_get_property(
    const InstanceScriptBinding& binding,
    const std::string& property_id) {
    if (!binding.active || !binding.has_on_get_property) {
        return std::nullopt;
    }

    SilkValue* key_val = silk_val_new_string(property_id.c_str());
    const SilkValue* args[] = { key_val };
    SilkValue* res = nullptr;
    const bool ok = silk_call_script_fn(vm, binding.script_id.c_str(), "on_get_property", args, 1, &res);
    silk_val_free(key_val);

    if (!ok) {
        print_error("Silk", "on_get_property error: " + last_error());
        return std::nullopt;
    }

    auto converted = silk_to_property(res);
    if (res) {
        silk_val_free(res);
    }
    return converted;
}

std::unordered_map<std::string, Property> SilkRuntime::call_on_property_collection(
    const InstanceScriptBinding& binding) {
    std::unordered_map<std::string, Property> collected;
    if (!binding.active || !binding.has_on_property_collection) {
        return collected;
    }

    SilkValue* map_res = nullptr;
    if (!silk_call_script_fn(vm, binding.script_id.c_str(), "on_property_collection", nullptr, 0, &map_res)) {
        print_error("Silk", "on_property_collection error: " + last_error());
        return collected;
    }

    if (map_res && value_type(map_res) == "Map") {
        ScopedCollector guard(helper_vm, this);
        const SilkValue* args[] = { map_res };
        SilkValue* iter_res = nullptr;
        if (!silk_call_script_fn(helper_vm, INTERNAL_SCRIPT_ID, "loom_iter_map", args, 1, &iter_res)) {
            print_error("Silk", "on_property_collection map iteration error: " + last_error());
        } else {
            silk_val_free(iter_res);
            for (auto& [k, v] : guard.state.map_entries) {
                collected.insert_or_assign(std::move(k), std::move(v));
            }
        }
    }

    if (map_res) {
        silk_val_free(map_res);
    }
    return collected;
}

void SilkRuntime::call_hook(const InstanceScriptBinding& binding, const char* fn_name) {
    if (!binding.active) {
        return;
    }
    SilkValue* res = nullptr;
    if (!silk_call_script_fn(vm, binding.script_id.c_str(), fn_name, nullptr, 0, &res)) {
        print_error("Silk", std::string(fn_name) + " error: " + last_error());
        return;
    }
    if (res) {
        silk_val_free(res);
    }
}

void SilkRuntime::call_on_update(const InstanceScriptBinding& binding, float delta) {
    if (!binding.active || !binding.has_on_update) {
        return;
    }
    SilkValue* dt = silk_val_new_float(delta);
    const SilkValue* args[] = { dt };
    SilkValue* res = nullptr;
    const bool ok = silk_call_script_fn(vm, binding.script_id.c_str(), "on_update", args, 1, &res);
    silk_val_free(dt);
    if (!ok) {
        print_error("Silk", "on_update error: " + last_error());
        return;
    }
    if (res) {
        silk_val_free(res);
    }
}

std::optional<Property> SilkRuntime::call_script_function(
    const InstanceScriptBinding& binding,
    const std::string& fn_name,
    const std::vector<Property>& args) {
    if (!binding.active) {
        throw std::runtime_error("Instance does not have an active script");
    }

    std::vector<SilkValue*> silk_args;
    std::vector<const SilkValue*> arg_ptrs;
    silk_args.reserve(args.size());
    arg_ptrs.reserve(args.size());
    for (const auto& arg : args) {
        SilkValue* sv = property_to_silk(arg);
        silk_args.push_back(sv);
        arg_ptrs.push_back(sv);
    }

    SilkValue* res = nullptr;
    const bool ok = silk_call_script_fn(
        vm,
        binding.script_id.c_str(),
        fn_name.c_str(),
        arg_ptrs.empty() ? nullptr : arg_ptrs.data(),
        arg_ptrs.size(),
        &res);

    for (SilkValue* sv : silk_args) {
        silk_val_free(sv);
    }

    if (!ok) {
        throw std::runtime_error("Error calling script function '" + fn_name + "': " + last_error());
    }

    auto converted = silk_to_property(res);
    if (res) {
        silk_val_free(res);
    }
    return converted;
}
