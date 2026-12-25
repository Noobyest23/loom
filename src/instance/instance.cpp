#include "instance.h"
#include "../core/scripting/silk_runtime.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace {
using InstanceRegistry = std::unordered_map<std::string, Instance::Creator>;

InstanceRegistry& instance_registry() {
    static InstanceRegistry registry;
    return registry;
}
} // namespace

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

bool Instance::is_class_registered(const std::string& class_name) {
    if (class_name == "Instance") {
        return true;
    }
    return instance_registry().find(class_name) != instance_registry().end();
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
    if (instance->get_class_name() != class_name &&
        instance->get_script_class_name() != class_name) {
        throw std::runtime_error(
            "Creator registered for '" + class_name + "' returned class '" +
            instance->get_class_name() + "'");
    }
    return instance;
}

std::string Instance::get_property_type(const std::string& name) const {
    const auto it = script_property_types.find(name);
    return it == script_property_types.end() ? std::string{} : it->second;
}

void Instance::attach_script(std::shared_ptr<SilkRuntime> runtime,
                             std::string env_id,
                             std::string class_name,
                             std::vector<std::string> prop_names,
                             std::unordered_map<std::string, std::string> prop_types) {
    script_runtime = std::move(runtime);
    script_env_id = std::move(env_id);
    script_class_name = std::move(class_name);
    script_property_names = std::move(prop_names);
    script_property_types = std::move(prop_types);
}

bool Instance::has_property(const std::string& name) const {
    if (std::find(script_property_names.begin(), script_property_names.end(), name) !=
        script_property_names.end()) {
        return true;
    }
    return native_properties.find(name) != native_properties.end();
}

PropertyValue Instance::get_property(const std::string& name) const {
    if (has_script()) {
        if (auto rt = script_runtime.lock()) {
            return rt->get_variable(*this, name);
        }
    }
    const auto it = native_properties.find(name);
    return it == native_properties.end() ? PropertyValue{} : it->second;
}

void Instance::set_property(const std::string& name, const PropertyValue& value) {
    if (auto obj = std::get_if<std::shared_ptr<Instance>>(&value)) {
        if (*obj) {
            script_object_refs.insert_or_assign(name, *obj);
        } else {
            script_object_refs.erase(name);
        }
    } else {
        script_object_refs.erase(name);
    }

    if (has_script()) {
        if (auto rt = script_runtime.lock()) {
            rt->set_variable(*this, name, value);
            return;
        }
    }
    native_properties.insert_or_assign(name, value);
}

PropertyValue Instance::call_script(const std::string& fn_name,
                                    const std::vector<PropertyValue>& args) {
    if (!has_script()) {
        return PropertyValue{};
    }
    auto rt = script_runtime.lock();
    if (!rt) {
        return PropertyValue{};
    }
    return rt->call_function(*this, fn_name, args);
}
