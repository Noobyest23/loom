#include "instance.h"
#include "../utils.h"
#include <json.hpp>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

using nlohmann::json;

namespace {
using InstanceRegistry = std::unordered_map<std::string, Instance::Creator>;

InstanceRegistry& instance_registry() {
    static InstanceRegistry registry;
    return registry;
}

json serialize_property(const Property& property) {
    return std::visit([](const auto& value) -> json {
        using T = std::decay_t<decltype(value)>;

        if constexpr (std::is_same_v<T, glm::vec2>) {
            return json::array({value.x, value.y});
        }
        else if constexpr (std::is_same_v<T, glm::vec3>) {
            return json::array({value.x, value.y, value.z});
        }
        else if constexpr (std::is_same_v<T, glm::vec4>) {
            return json::array({value.x, value.y, value.z, value.w});
        }
        else {
            return value;
        }
    }, property);
}

Property deserialize_property(const json& value, const Property& existing) {
    return std::visit([&value](const auto& current) -> Property {
        using T = std::decay_t<decltype(current)>;

        if constexpr (std::is_same_v<T, glm::vec2>) {
            if (!value.is_array() || value.size() != 2) {
                throw std::runtime_error("Expected a two-element array for vec2 property");
            }
            return glm::vec2(value[0].get<float>(), value[1].get<float>());
        }
        else if constexpr (std::is_same_v<T, glm::vec3>) {
            if (!value.is_array() || value.size() != 3) {
                throw std::runtime_error("Expected a three-element array for vec3 property");
            }
            return glm::vec3(
                value[0].get<float>(), value[1].get<float>(), value[2].get<float>());
        }
        else if constexpr (std::is_same_v<T, glm::vec4>) {
            if (!value.is_array() || value.size() != 4) {
                throw std::runtime_error("Expected a four-element array for vec4 property");
            }
            return glm::vec4(
                value[0].get<float>(), value[1].get<float>(),
                value[2].get<float>(), value[3].get<float>());
        }
        else {
            return value.get<T>();
        }
    }, existing);
}

Property deserialize_dynamic_property(const json& value) {
    if (value.is_boolean()) {
        return value.get<bool>();
    }
    if (value.is_number_integer()) {
        return value.get<int>();
    }
    if (value.is_number_float()) {
        return value.get<float>();
    }
    if (value.is_string()) {
        return value.get<std::string>();
    }
    if (value.is_array()) {
        auto read_number = [](const json& elem) -> float {
            if (!elem.is_number()) {
                throw std::runtime_error("Vector array elements must be numbers");
            }
            return elem.get<float>();
        };
        if (value.size() == 2) {
            return glm::vec2(read_number(value[0]), read_number(value[1]));
        }
        if (value.size() == 3) {
            return glm::vec3(read_number(value[0]), read_number(value[1]), read_number(value[2]));
        }
        if (value.size() == 4) {
            return glm::vec4(
                read_number(value[0]), read_number(value[1]),
                read_number(value[2]), read_number(value[3]));
        }
    }
    throw std::runtime_error("Unsupported dynamic property JSON value");
}

json read_instance_file(const std::string& filepath) {
    std::ifstream input(filepath);
    if (!input) {
        throw std::runtime_error("Unable to open instance file for reading: " + filepath);
    }

    auto data = json::parse(input);
    if (!data.is_object() || !data.contains("class") ||
        !data["class"].is_string() || !data.contains("properties") ||
        !data["properties"].is_object()) {
        throw std::runtime_error("Invalid instance file: expected class and properties fields");
    }
    return data;
}

std::vector<std::pair<std::string, Property>> decode_properties(
    const json& data,
    const std::unordered_map<std::string, std::shared_ptr<Property>>& existing_properties
) {
    std::vector<std::pair<std::string, Property>> decoded;
    const auto& serialized_properties = data["properties"];
    decoded.reserve(serialized_properties.size());

    for (auto property = serialized_properties.begin();
         property != serialized_properties.end(); ++property) {
        if (property.key() == "script") {
            continue;
        }

        const auto existing = existing_properties.find(property.key());
        try {
            if (existing != existing_properties.end() && existing->second) {
                decoded.emplace_back(
                    property.key(), deserialize_property(property.value(), *existing->second));
            }
            else {
                decoded.emplace_back(
                    property.key(), deserialize_dynamic_property(property.value()));
            }
        }
        catch (const std::exception& error) {
            throw std::runtime_error(
                "Invalid value for instance property '" + property.key() + "': " + error.what());
        }
    }
    return decoded;
}

void apply_instance_properties(Instance& instance, const json& data,
    const std::function<void(const std::string&, std::shared_ptr<Property>)>& apply_fn) {
    const auto& serialized_properties = data["properties"];
    if (serialized_properties.contains("script")) {
        if (!serialized_properties["script"].is_string()) {
            throw std::runtime_error("Invalid value for instance property 'script': expected string");
        }
        apply_fn(
            "script",
            std::make_shared<Property>(serialized_properties["script"].get<std::string>()));
    }

    const auto existing_properties = instance.get_properties_mut();
    const auto decoded = decode_properties(data, existing_properties);
    for (const auto& [property_id, property] : decoded) {
        apply_fn(property_id, std::make_shared<Property>(property));
    }
}

std::string read_text_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Unable to open script file: " + path);
    }
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}
}

Instance::Instance()
    : name(std::make_shared<Property>(std::string{})),
      filepath(std::make_shared<Property>(std::string{})),
      script(std::make_shared<Property>(std::string{})) {
    properties.emplace("name", name);
    properties.emplace("filepath", filepath);
    properties.emplace("script", script);
}

Instance::~Instance() {
    if (script_ref) {
        script_ref->instance = nullptr;
    }
    if (script_state.active) {
        SilkRuntime::global()->unbind_script(script_state);
    }
}

void Instance::register_class(std::string class_name, Creator creator) {
    if (class_name.empty() || class_name == "Instance") {
        throw std::invalid_argument("Cannot register an empty class name or replace Instance");
    }
    if (!creator) {
        throw std::invalid_argument("Cannot register an instance class without a creator");
    }

    const auto [it, inserted] = instance_registry().emplace(
        std::move(class_name), std::move(creator));
    if (!inserted) {
        throw std::runtime_error("Instance class is already registered: " + it->first);
    }
}

std::shared_ptr<Instance> Instance::create(std::string class_name) {
    if (class_name == "Instance") {
        return std::make_shared<Instance>();
    }

    const auto it = instance_registry().find(class_name);
    if (it == instance_registry().end()) {
        throw std::invalid_argument("Unknown instance class: " + class_name);
    }

    auto instance = it->second();
    if (!instance) {
        throw std::runtime_error("Creator returned a null instance for class: " + class_name);
    }
    if (instance->get_class_name() != class_name) {
        throw std::runtime_error(
            "Creator registered for '" + class_name + "' returned class '" +
            instance->get_class_name() + "'");
    }
    return instance;
}

void Instance::set(std::string property_id, std::shared_ptr<Property> property) {
    try {
        on_set_property(property_id, property);
    }
    catch (std::exception& e) {
        print_error("Instance", std::string("error trying to set a property: ") + e.what());
    }
}

Property Instance::get(std::string property_id) {
    try {
        auto property = on_get_property(property_id);
        if (!property) {
            throw std::invalid_argument("Property not found: " + property_id);
        }
        return Property(*property);
    }
    catch (std::exception& e) {
        print_error("Instance", std::string("error trying to get a property: ") + e.what());
        throw;
    }
}

std::unordered_map<std::string, std::shared_ptr<Property>> Instance::get_properties_mut() {
    return on_property_collection();
}

std::unordered_map<std::string, Property> Instance::get_properties() {
    auto properties = on_property_collection();
    std::unordered_map<std::string, Property> properties_unmut;
    for (auto pair : properties) {
        properties_unmut[pair.first] = Property(*pair.second.get());
    }
    return properties_unmut;
}

std::shared_ptr<Property> Instance::get_mut(std::string property_id) {
    try {
        return on_get_property(property_id);
    }
    catch (std::exception& e) {
        print_error("Instance", std::string("error trying to get a property: ") + e.what());
        throw;
    }
}

int Instance::get_int(std::string id) { return get_as<int>(std::move(id)); }
float Instance::get_float(std::string id) { return get_as<float>(std::move(id)); }
bool Instance::get_bool(std::string id) { return get_as<bool>(std::move(id)); }
std::string Instance::get_string(std::string id) { return get_as<std::string>(std::move(id)); }
glm::vec2 Instance::get_vec2(std::string id) { return get_as<glm::vec2>(std::move(id)); }
glm::vec3 Instance::get_vec3(std::string id) { return get_as<glm::vec3>(std::move(id)); }
glm::vec4 Instance::get_vec4(std::string id) { return get_as<glm::vec4>(std::move(id)); }

int& Instance::get_mut_int(std::string id) { return get_mut_as<int>(std::move(id)); }
float& Instance::get_mut_float(std::string id) { return get_mut_as<float>(std::move(id)); }
bool& Instance::get_mut_bool(std::string id) { return get_mut_as<bool>(std::move(id)); }
std::string& Instance::get_mut_string(std::string id) { return get_mut_as<std::string>(std::move(id)); }
glm::vec2& Instance::get_mut_vec2(std::string id) { return get_mut_as<glm::vec2>(std::move(id)); }
glm::vec3& Instance::get_mut_vec3(std::string id) { return get_mut_as<glm::vec3>(std::move(id)); }
glm::vec4& Instance::get_mut_vec4(std::string id) { return get_mut_as<glm::vec4>(std::move(id)); }

bool Instance::add_property(std::string property_id, Property default_value) {
    if (property_id.empty()) {
        throw std::invalid_argument("Cannot add a property with an empty id");
    }
    if (properties.find(property_id) != properties.end()) {
        return false;
    }
    on_set_property(std::move(property_id), std::make_shared<Property>(std::move(default_value)));
    return true;
}

bool Instance::has_property(const std::string& property_id) const {
    const auto it = properties.find(property_id);
    return it != properties.end() && it->second != nullptr;
}

bool Instance::remove_property(const std::string& property_id) {
    if (property_id == "name" || property_id == "filepath" || property_id == "script") {
        throw std::invalid_argument("Cannot remove built-in property: " + property_id);
    }
    return properties.erase(property_id) > 0;
}

std::shared_ptr<Property> Instance::get_stored_property(const std::string& property_id) const {
    const auto it = properties.find(property_id);
    return it == properties.end() ? nullptr : it->second;
}

void Instance::attach_script(const std::string& script_path) {
    if (script_path.empty()) {
        detach_script();
        return;
    }
    load_script_from_file(script_path);
}

void Instance::attach_script_source(const std::string& source, const std::string& script_name) {
    std::string error;
    if (!SilkRuntime::global()->bind_script(script_reference(), script_state, source, error)) {
        throw std::runtime_error("Failed to evaluate Silk script: " + error);
    }
    script = std::make_shared<Property>(script_name);
    properties["script"] = script;
}

void Instance::detach_script() {
    SilkRuntime::global()->unbind_script(script_state);
    script = std::make_shared<Property>(std::string{});
    properties["script"] = script;
}

bool Instance::has_script() const {
    return script_state.active;
}

std::string Instance::get_script_path() const {
    if (!script) {
        return {};
    }
    if (const auto* path = std::get_if<std::string>(script.get())) {
        return *path;
    }
    return {};
}

std::optional<Property> Instance::call_script_function(
    const std::string& fn_name,
    const std::vector<Property>& args) {
    return SilkRuntime::global()->call_script_function(script_state, fn_name, args);
}

std::shared_ptr<ScriptInstanceRef> Instance::script_reference() {
    if (!script_ref) {
        script_ref = std::make_shared<ScriptInstanceRef>();
        script_ref->instance = this;
    }
    return script_ref;
}

void Instance::load_script_from_file(const std::string& path) {
    const std::string source = read_text_file(path);
    std::string error;
    if (!SilkRuntime::global()->bind_script(script_reference(), script_state, source, error)) {
        throw std::runtime_error("Failed to evaluate Silk script '" + path + "': " + error);
    }
    script = std::make_shared<Property>(path);
    properties["script"] = script;
}

void Instance::invoke_script_ready() {
    if (script_state.active && script_state.has_on_ready) {
        SilkRuntime::global()->call_hook(script_state, "on_ready");
    }
}

void Instance::invoke_script_update(float delta) {
    if (script_state.active && script_state.has_on_update) {
        SilkRuntime::global()->call_on_update(script_state, delta);
    }
}

void Instance::invoke_script_draw() {
    if (script_state.active && script_state.has_on_draw) {
        SilkRuntime::global()->call_hook(script_state, "on_draw");
    }
}

void Instance::invoke_script_free() {
    if (script_state.active && script_state.has_on_free) {
        SilkRuntime::global()->call_hook(script_state, "on_free");
    }
}

void Instance::on_set_property(std::string property_id, std::shared_ptr<Property> property) {
    if (!property) {
        throw std::invalid_argument("Cannot assign a null property");
    }

    if (property_id == "script") {
        if (!std::holds_alternative<std::string>(*property)) {
            throw std::invalid_argument("Incorrect type for assigning to 'script'");
        }
        const auto& path = std::get<std::string>(*property);
        if (path.empty()) {
            detach_script();
        }
        else {
            load_script_from_file(path);
        }
        return;
    }

    if (property_id == "name" || property_id == "filepath") {
        if (!std::holds_alternative<std::string>(*property)) {
            throw std::invalid_argument("Incorrect type for assigning to '" + property_id + "'");
        }
    }

    if (script_state.active && script_state.has_on_set_property && script_state.set_hook_depth == 0) {
        struct SetHookGuard {
            InstanceScriptBinding& binding;
            SetHookGuard(InstanceScriptBinding& b, const std::string& id) : binding(b) {
                ++binding.set_hook_depth;
                binding.set_overridden_in_hook = false;
                binding.active_set_property = id;
            }
            ~SetHookGuard() {
                --binding.set_hook_depth;
                binding.active_set_property.clear();
            }
        } guard(script_state, property_id);

        bool handled_by_return = false;
        SilkRuntime::global()->call_on_set_property(
            script_state, property_id, *property, handled_by_return);
        if (handled_by_return || script_state.set_overridden_in_hook) {
            return;
        }
    }
    else if (script_state.set_hook_depth > 0 && property_id == script_state.active_set_property) {
        script_state.set_overridden_in_hook = true;
    }

    const auto existing = properties.find(property_id);
    if (existing != properties.end() && existing->second &&
        existing->second->index() != property->index()) {
        throw std::invalid_argument("Incorrect type for assigning to '" + property_id + "'");
    }

    properties[property_id] = property;
    if (property_id == "name") {
        name = property;
    }
    else if (property_id == "filepath") {
        filepath = property;
    }
}

std::shared_ptr<Property> Instance::on_get_property(std::string property_id) {
    if (property_id != "script" &&
        script_state.active &&
        script_state.has_on_get_property &&
        script_state.get_hook_depth == 0) {
        struct GetHookGuard {
            InstanceScriptBinding& binding;
            explicit GetHookGuard(InstanceScriptBinding& b) : binding(b) { ++binding.get_hook_depth; }
            ~GetHookGuard() { --binding.get_hook_depth; }
        } guard(script_state);

        if (auto overridden = SilkRuntime::global()->call_on_get_property(script_state, property_id)) {
            return std::make_shared<Property>(std::move(*overridden));
        }
    }

    const auto property = properties.find(property_id);
    return property == properties.end() ? nullptr : property->second;
}

std::unordered_map<std::string, std::shared_ptr<Property>> Instance::on_property_collection() {
    auto collected = properties;
    if (script_state.active &&
        script_state.has_on_property_collection &&
        script_state.collect_hook_depth == 0) {
        struct CollectHookGuard {
            InstanceScriptBinding& binding;
            explicit CollectHookGuard(InstanceScriptBinding& b) : binding(b) { ++binding.collect_hook_depth; }
            ~CollectHookGuard() { --binding.collect_hook_depth; }
        } guard(script_state);

        auto extra = SilkRuntime::global()->call_on_property_collection(script_state);
        for (auto& [key, val] : extra) {
            collected[key] = std::make_shared<Property>(std::move(val));
        }
    }
    return collected;
}

void Instance::save() {
    auto properties = get_properties_mut();
    const auto filepath_it = properties.find("filepath");
    if (filepath_it == properties.end() || !filepath_it->second) {
        throw std::runtime_error("Cannot save instance without a filepath property");
    }

    const auto* save_path = std::get_if<std::string>(filepath_it->second.get());
    if (save_path == nullptr || save_path->empty()) {
        throw std::runtime_error("Cannot save instance: filepath must be a non-empty string");
    }

    json data = {
        {"class", get_class_name()},
        {"properties", json::object()}
    };
    for (const auto& [property_id, property] : properties) {
        if (!property) {
            throw std::runtime_error("Cannot save instance: property '" + property_id + "' is unset");
        }
        data["properties"][property_id] = serialize_property(*property);
    }

    std::ofstream output(*save_path);
    if (!output) {
        throw std::runtime_error("Unable to open instance file for writing: " + *save_path);
    }
    output << data.dump(4) << '\n';
    if (!output) {
        throw std::runtime_error("Unable to write instance file: " + *save_path);
    }

}

void Instance::load() {
    const auto properties = on_property_collection();
    const auto filepath_it = properties.find("filepath");
    if (filepath_it == properties.end() || !filepath_it->second) {
        throw std::runtime_error("Cannot load instance without a filepath property");
    }
    const auto* load_path = std::get_if<std::string>(filepath_it->second.get());
    if (load_path == nullptr || load_path->empty()) {
        throw std::runtime_error("Cannot load instance: filepath must be a non-empty string");
    }

    const auto data = read_instance_file(*load_path);
    const auto class_name = data["class"].get<std::string>();
    if (class_name != get_class_name()) {
        throw std::runtime_error(
            "Cannot load class '" + class_name + "' into instance of class '" +
            get_class_name() + "'");
    }

    apply_instance_properties(
        *this,
        data,
        [this](const std::string& property_id, std::shared_ptr<Property> property) {
            on_set_property(property_id, std::move(property));
        });
}

std::shared_ptr<Instance> Instance::load(const std::string& filepath) {
    const auto data = read_instance_file(filepath);
    auto instance = create(data["class"].get<std::string>());
    *instance->filepath = filepath;

    apply_instance_properties(
        *instance,
        data,
        [&instance](const std::string& property_id, std::shared_ptr<Property> property) {
            instance->on_set_property(property_id, std::move(property));
        });
    return instance;
}