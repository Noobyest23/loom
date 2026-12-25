#ifndef LOOM_ASSET_H
#define LOOM_ASSET_H

#include "../instance.h"
#include <json.hpp>

using json = nlohmann::json;

class Asset : public Instance {
    public:

    Asset(std::string file);
    Asset() = default;
    ~Asset() override = default;

    std::string get_class_name() override { return "Asset"; };

    void save();
    void load();

    void set_filepath(std::string file) { filepath = std::move(file); };
    const std::string& get_filepath() const { return filepath; };

    protected:

    virtual json on_save();
    virtual void on_load(json& data);

    std::string filepath;

};

#endif