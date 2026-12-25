#ifndef LOOM_SILK_RUNTIME_H
#define LOOM_SILK_RUNTIME_H

#include "../../instance/instance.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct SilkVM;
struct SilkValue;

struct ScriptClassInfo {
    std::string class_name;
    std::string base_class;
    std::string source_path;
    std::string preprocessed_source;
    std::vector<std::string> property_names;
    std::unordered_map<std::string, std::string> property_types;
};

class SilkRuntime : public std::enable_shared_from_this<SilkRuntime> {
    public:

    static constexpr std::size_t INSTANCE_TYPE_ID = 0x4C4F4F4D00000001ULL;

    SilkRuntime();
    ~SilkRuntime();

    SilkRuntime(const SilkRuntime&) = delete;
    SilkRuntime& operator=(const SilkRuntime&) = delete;

    static std::shared_ptr<SilkRuntime> global();

    static ScriptClassInfo preprocess_script(const std::string& source,
                                             const std::string& source_path = "");

    static void register_builtin_classes();

    const ScriptClassInfo& register_script(const std::string& source,
                                           const std::string& source_path = "");
    const ScriptClassInfo& load_script(const std::string& filepath);
    void load_scripts_from_directory(const std::string& directory);

    bool has_script_class(const std::string& class_name) const;
    const ScriptClassInfo* get_script_class(const std::string& class_name) const;

    std::shared_ptr<Instance> instantiate(const std::string& class_name);

    PropertyValue get_variable(const Instance& instance, const std::string& name) const;
    void set_variable(Instance& instance, const std::string& name, const PropertyValue& value);
    bool has_function(const Instance& instance, const std::string& fn_name) const;
    PropertyValue call_function(Instance& instance,
                                const std::string& fn_name,
                                const std::vector<PropertyValue>& args = {});

    std::string get_last_error() const;
    SilkVM* get_vm() const { return vm; }

    private:

    void collect_inheritance_chain(const std::string& class_name,
                                   std::vector<const ScriptClassInfo*>& chain,
                                   std::string& root_native_base) const;

    SilkValue* to_silk_value(const PropertyValue& value) const;
    PropertyValue from_silk_value(const Instance& instance,
                                  const std::string& prop_name_hint,
                                  const SilkValue* value) const;
    std::string query_value_type(const std::string& env_id, const SilkValue* value) const;

    SilkVM* vm = nullptr;
    SilkVM* helper_vm = nullptr;
    std::unordered_map<std::string, ScriptClassInfo> script_classes;
    std::uint64_t next_instance_id = 1;
};

#endif
