#ifndef NOVA_INSTANCE_H
#define NOVA_INSTANCE_H

#include <functional>
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

class Instance;
class SilkRuntime;

using PropertyValue = std::variant<
    std::monostate,
    int,
    float,
    bool,
    std::string,
    std::shared_ptr<Instance>
>;

class Instance {
    public:

    virtual ~Instance() = default;
    virtual std::string get_class_name() { return "Instance"; }

    using Creator = std::function<std::shared_ptr<Instance>()>;
    static void register_class(std::string class_name, Creator creator);
    static bool is_class_registered(const std::string& class_name);
    static std::shared_ptr<Instance> create(std::string class_name);

    bool has_script() const { return !script_env_id.empty(); }
    const std::string& get_script_class_name() const { return script_class_name; }
    const std::string& get_script_env_id() const { return script_env_id; }
    const std::vector<std::string>& get_script_properties() const { return script_property_names; }
    std::string get_property_type(const std::string& name) const;

    void attach_script(std::shared_ptr<SilkRuntime> runtime,
                       std::string env_id,
                       std::string class_name,
                       std::vector<std::string> prop_names,
                       std::unordered_map<std::string, std::string> prop_types);

    bool has_property(const std::string& name) const;
    PropertyValue get_property(const std::string& name) const;
    void set_property(const std::string& name, const PropertyValue& value);

    PropertyValue call_script(const std::string& fn_name,
                              const std::vector<PropertyValue>& args = {});

    protected:

    std::shared_ptr<SilkRuntime> get_script_runtime() const { return script_runtime.lock(); }

    private:

    friend class SilkRuntime;

    std::weak_ptr<SilkRuntime> script_runtime;
    std::string script_env_id;
    std::string script_class_name;
    std::vector<std::string> script_property_names;
    std::unordered_map<std::string, std::string> script_property_types;
    std::unordered_map<std::string, PropertyValue> native_properties;
    std::unordered_map<std::string, std::shared_ptr<Instance>> script_object_refs;
};

#endif
