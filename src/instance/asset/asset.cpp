#include "asset.h"
#include <json.hpp>
#include "../../utils.h"

using nlohmann::json;

Asset::Asset(std::string file) {
  filepath = file;
  load();
}

void Asset::save() {
    json data = on_save();
    
    File file(filepath);
    file.write(data.dump());

    file.save();
}

void Asset::load() {
    File file(filepath);
    file.load();
    json data = json::parse(file.get_contents());
    on_load(data);
}

json Asset::on_save() {
    json data;
    data["filepath"] = filepath;

    if (has_script()) {
        data["class"] = get_script_class_name();
        json props = json::object();
        for (const auto& prop_name : get_script_properties()) {
            const PropertyValue value = get_property(prop_name);
            if (std::holds_alternative<std::monostate>(value)) {
                props[prop_name] = nullptr;
            } else if (auto v = std::get_if<int>(&value)) {
                props[prop_name] = *v;
            } else if (auto v = std::get_if<float>(&value)) {
                props[prop_name] = *v;
            } else if (auto v = std::get_if<bool>(&value)) {
                props[prop_name] = *v;
            } else if (auto v = std::get_if<std::string>(&value)) {
                props[prop_name] = *v;
            } else if (auto v = std::get_if<std::shared_ptr<Instance>>(&value)) {
                if (auto asset = std::dynamic_pointer_cast<Asset>(*v); asset && !asset->get_filepath().empty()) {
                    props[prop_name] = {{"asset", asset->get_filepath()}};
                } else {
                    props[prop_name] = nullptr;
                }
            }
        }
        data["properties"] = std::move(props);
    }

    return data;
}

void Asset::on_load(json& data) {
    if (data.contains("filepath") && data["filepath"].is_string()) {
        filepath = data["filepath"].get<std::string>();
    }

    if (has_script() && data.contains("properties") && data["properties"].is_object()) {
        for (auto it = data["properties"].begin(); it != data["properties"].end(); ++it) {
            const std::string& prop_name = it.key();
            const json& val = it.value();
            if (val.is_null()) {
                set_property(prop_name, std::monostate{});
            } else if (val.is_boolean()) {
                set_property(prop_name, val.get<bool>());
            } else if (val.is_number_integer()) {
                set_property(prop_name, val.get<int>());
            } else if (val.is_number_float()) {
                set_property(prop_name, val.get<float>());
            } else if (val.is_string()) {
                set_property(prop_name, val.get<std::string>());
            }
        }
    }
}