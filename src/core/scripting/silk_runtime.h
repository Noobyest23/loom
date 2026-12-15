#ifndef LOOM_SILK_RUNTIME_H
#define LOOM_SILK_RUNTIME_H

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include <glm/glm.hpp>

#include "silk.h"

class Instance;

using Property = std::variant<
    int, float, bool, std::string,
    glm::vec2, glm::vec3, glm::vec4>;

struct ScriptInstanceRef {
    Instance* instance = nullptr;
};

struct InstanceScriptBinding {
    std::string script_id;
    bool active = false;
    bool has_on_set_property = false;
    bool has_on_get_property = false;
    bool has_on_property_collection = false;
    bool has_on_ready = false;
    bool has_on_update = false;
    bool has_on_draw = false;
    bool has_on_free = false;
    int set_hook_depth = 0;
    int get_hook_depth = 0;
    int collect_hook_depth = 0;
    bool set_overridden_in_hook = false;
    std::string active_set_property;
};

class SilkRuntime {
public:
    SilkRuntime();
    ~SilkRuntime();

    SilkRuntime(const SilkRuntime&) = delete;
    SilkRuntime& operator=(const SilkRuntime&) = delete;

    static std::shared_ptr<SilkRuntime> global();

    bool bind_script(
        std::shared_ptr<ScriptInstanceRef> ref,
        InstanceScriptBinding& binding,
        const std::string& source,
        std::string& out_error);

    void unbind_script(InstanceScriptBinding& binding);

    bool has_script_function(const InstanceScriptBinding& binding, const std::string& fn_name) const;

    bool call_on_set_property(
        const InstanceScriptBinding& binding,
        const std::string& property_id,
        const Property& value,
        bool& handled_by_return);

    std::optional<Property> call_on_get_property(
        const InstanceScriptBinding& binding,
        const std::string& property_id);

    std::unordered_map<std::string, Property> call_on_property_collection(
        const InstanceScriptBinding& binding);

    void call_hook(const InstanceScriptBinding& binding, const char* fn_name);
    void call_on_update(const InstanceScriptBinding& binding, float delta);

    std::optional<Property> call_script_function(
        const InstanceScriptBinding& binding,
        const std::string& fn_name,
        const std::vector<Property>& args = {});

    SilkVM* vm_handle() const { return vm; }

private:
    friend struct SilkRuntimeNativeBridge;

    void register_builtins();
    std::string last_error() const;
    std::string value_type(const SilkValue* val) const;
    SilkValue* property_to_silk(const Property& prop) const;
    std::optional<Property> silk_to_property(
        const SilkValue* val,
        const Property* existing_hint = nullptr) const;
    SilkValue* make_instance_userdata(
        std::shared_ptr<ScriptInstanceRef> ref,
        std::shared_ptr<Instance> owned = nullptr) const;

    SilkVM* vm = nullptr;
    SilkVM* helper_vm = nullptr;
    uint64_t next_script_id = 1;
};

#endif
