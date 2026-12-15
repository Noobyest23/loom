#ifndef NOVA_INSTANCE_H
#define NOVA_INSTANCE_H

#include "../core/scripting/silk_runtime.h"

#include <string>
#include <variant>
#include <glm/glm.hpp>
#include <unordered_map>
#include <memory>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

class Instance {
    public:

    Instance();
    virtual ~Instance();

    // Property Management
    void set(std::string property_id, std::shared_ptr<Property> property);
    bool add_property(std::string property_id, Property default_value);
    bool has_property(const std::string& property_id) const;
    bool remove_property(const std::string& property_id);
    std::shared_ptr<Property> get_stored_property(const std::string& property_id) const;

    std::shared_ptr<Property> get_mut(std::string id);
    Property get(std::string id);
    std::unordered_map<std::string, Property> get_properties();
    std::unordered_map<std::string, std::shared_ptr<Property>> get_properties_mut();

    template<typename T>
    T get_as(std::string id) {
        auto property = get_mut(std::move(id));
        if (!property) {
            throw std::runtime_error("Property not found");
        }
        return std::get<T>(*property);
    }

    template<typename T>
    T& get_mut_as(std::string id) {
        auto property = get_mut(std::move(id));
        if (!property) {
            throw std::runtime_error("Property not found");
        }
        return std::get<T>(*property);
    }

    template<typename T>
    T get(std::string id) {
        return get_as<T>(std::move(id));
    }

    template<typename T>
    T& get_mut(std::string id) {
        return get_mut_as<T>(std::move(id));
    }

    int get_int(std::string id);
    float get_float(std::string id);
    bool get_bool(std::string id);
    std::string get_string(std::string id);
    glm::vec2 get_vec2(std::string id);
    glm::vec3 get_vec3(std::string id);
    glm::vec4 get_vec4(std::string id);

    int& get_mut_int(std::string id);
    float& get_mut_float(std::string id);
    bool& get_mut_bool(std::string id);
    std::string& get_mut_string(std::string id);
    glm::vec2& get_mut_vec2(std::string id);
    glm::vec3& get_mut_vec3(std::string id);
    glm::vec4& get_mut_vec4(std::string id);

    // Scripting
    void attach_script(const std::string& script_path);
    void attach_script_source(const std::string& source, const std::string& script_name = "");
    void detach_script();
    bool has_script() const;
    std::string get_script_path() const;
    std::optional<Property> call_script_function(
        const std::string& fn_name,
        const std::vector<Property>& args = {});
    std::shared_ptr<ScriptInstanceRef> script_reference();
    const InstanceScriptBinding& script_binding() const { return script_state; }

    // Save / Load
    void save();
    void load();

    virtual std::string get_class_name() { return "Instance";}

    using Creator = std::function<std::shared_ptr<Instance>()>;
    static void register_class(std::string class_name, Creator creator);
    static std::shared_ptr<Instance> create(std::string class_name);
    static std::shared_ptr<Instance> load(const std::string& filepath);

    protected:

    virtual void on_set_property(std::string property_id, std::shared_ptr<Property> property);
    virtual std::shared_ptr<Property> on_get_property(std::string property_id);
    virtual std::unordered_map<std::string, std::shared_ptr<Property>> on_property_collection();

    void invoke_script_ready();
    void invoke_script_update(float delta);
    void invoke_script_draw();
    void invoke_script_free();

    std::shared_ptr<Property> name;
    std::shared_ptr<Property> filepath;
    std::shared_ptr<Property> script;
    std::unordered_map<std::string, std::shared_ptr<Property>> properties;

    private:

    void load_script_from_file(const std::string& path);

    std::shared_ptr<ScriptInstanceRef> script_ref;
    InstanceScriptBinding script_state;
};

#endif