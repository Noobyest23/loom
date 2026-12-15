#include "scene.h"

#include "../../instance/instance.h"
#include "../../instance/object/object.h"
#include "../../instance/object/object_2d/object_2d.h"
#include "../../instance/object/object_2d/camera_2d.h"
#include "../../instance/object/object_3d/object_3d.h"
#include "../../instance/object/object_3d/camera_3d.h"
#include "../../instance/object/object_3d/primitive_3d.h"
#include "../../instance/asset/asset.h"
#include "../../instance/asset/image.h"
#include "../../instance/asset/shader.h"
#include "../../instance/asset/material.h"
#include "../../instance/asset/mesh.h"

#include <json.hpp>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

using json = nlohmann::json;

namespace {
Primitive3D::Type read_primitive_type(const json& value) {
    if (value.is_string()) {
        const std::string name = value.get<std::string>();
        if (name == "Plane") return Primitive3D::Type::Plane;
        if (name == "Cube") return Primitive3D::Type::Cube;
        if (name == "Sphere") return Primitive3D::Type::Sphere;
        if (name == "Cylinder") return Primitive3D::Type::Cylinder;
        if (name == "Cone") return Primitive3D::Type::Cone;
        throw std::runtime_error("Unknown primitive type: " + name);
    }
    if (value.is_number_integer()) {
        return static_cast<Primitive3D::Type>(value.get<int>());
    }
    throw std::runtime_error("Primitive type must be a name or integer");
}

std::optional<glm::vec2> read_vec2(const json& value) {
    if (!value.is_array() || value.size() != 2) return std::nullopt;
    return glm::vec2(value[0].get<float>(), value[1].get<float>());
}

std::optional<glm::vec3> read_vec3(const json& value) {
    if (!value.is_array() || value.size() != 3) return std::nullopt;
    return glm::vec3(value[0].get<float>(), value[1].get<float>(), value[2].get<float>());
}

std::shared_ptr<Property> property_from_json(const json& value) {
    if (value.is_string()) return std::make_shared<Property>(value.get<std::string>());
    if (value.is_number_float()) return std::make_shared<Property>(value.get<float>());
    if (value.is_number_integer()) return std::make_shared<Property>(value.get<int>());
    if (value.is_boolean()) return std::make_shared<Property>(value.get<bool>());
    if (auto vec2 = read_vec2(value)) return std::make_shared<Property>(*vec2);
    if (auto vec3 = read_vec3(value)) return std::make_shared<Property>(*vec3);
    if (value.is_array() && value.size() == 4) {
        return std::make_shared<Property>(glm::vec4(
            value[0].get<float>(), value[1].get<float>(),
            value[2].get<float>(), value[3].get<float>()));
    }
    throw std::runtime_error("Unsupported property JSON value");
}

void apply_properties(Instance& instance, const json& properties) {
    if (!properties.is_object()) return;
    if (properties.contains("script")) {
        instance.set("script", property_from_json(properties["script"]));
    }
    for (auto property = properties.begin(); property != properties.end(); ++property) {
        if (property.key() == "filepath" || property.key() == "script") continue;
        instance.set(property.key(), property_from_json(property.value()));
    }
}

void apply_transform(Object3D& object, const json& node) {
    if (node.contains("position") && node["position"].is_array()) {
        if (auto value = read_vec3(node["position"])) object.translate(*value);
    }
    if (node.contains("rotation") && node["rotation"].is_array()) {
        if (auto value = read_vec3(node["rotation"])) object.rotate(value->x, *value);
    }
    if (node.contains("scale") && node["scale"].is_array()) {
        if (auto value = read_vec3(node["scale"])) object.scale(*value);
    }
}

std::shared_ptr<Instance> create_asset(const std::string& name, const json& data,
                                       std::unordered_map<std::string, std::shared_ptr<Instance>>& assets) {
    if (!data.is_object() || !data.contains("class") || !data["class"].is_string()) {
        throw std::runtime_error("Invalid scene asset '" + name + "': expected class");
    }

    const std::string type = data["class"].get<std::string>();
    std::shared_ptr<Instance> asset;

    if (type == "Image") {
        const auto& properties = data.value("properties", json::object());
        const std::string path = properties.value("filepath", "");
        const bool flip = properties.value("flip_vertically", true);
        asset = std::make_shared<Image>(path.c_str(), flip);
    }
    else if (type == "Shader") {
        const auto& properties = data.value("properties", json::object());
        const std::string vertex = properties.value("vertex_file", "");
        const std::string fragment = properties.value("fragment_file", "");
        asset = std::make_shared<Shader>(vertex.c_str(), fragment.c_str());
    }
    else if (type == "Material") {
        return nullptr;
    }
    else {
        throw std::runtime_error("Unknown scene asset class '" + type + "' for '" + name + "'");
    }

    asset->set("name", std::make_shared<Property>(name));
    if (data.contains("properties") && data["properties"].is_object()) {
        apply_properties(*asset, data["properties"]);
    }
    assets[name] = asset;
    return asset;
}

std::shared_ptr<Object> create_object(const json& node,
                                      std::unordered_map<std::string, std::shared_ptr<Instance>>& assets,
                                      std::shared_ptr<Camera3D>& camera,
                                      std::shared_ptr<Primitive3D>& primitive) {
    if (!node.is_object()) throw std::runtime_error("Invalid scene object node");

    const std::string type = node.value("class", "Object");
    std::shared_ptr<Object> object;

    if (type == "Object") object = std::make_shared<Object>();
    else if (type == "Object2D") object = std::make_shared<Object2D>();
    else if (type == "Object3D") object = std::make_shared<Object3D>();
    else if (type == "Camera2D") object = std::make_shared<Camera2D>();
    else if (type == "Camera3D") {
        auto created = std::make_shared<Camera3D>();
        camera = created;
        object = created;
    }
    else if (type == "Primitive3D") {
        Primitive3D::Type primitive_type = Primitive3D::Type::Cube;
        if (node.contains("properties") && node["properties"].contains("type")) {
            primitive_type = read_primitive_type(node["properties"]["type"]);
        }
        auto created = std::make_shared<Primitive3D>(primitive_type);
        primitive = created;
        object = created;
    }
    else {
        throw std::runtime_error("Unknown scene object class: " + type);
    }

    if (node.contains("properties") && node["properties"].is_object()) {
        apply_properties(*object, node["properties"]);
    }

    if (auto object3d = std::dynamic_pointer_cast<Object3D>(object)) {
        apply_transform(*object3d, node);
    }

    if (node.contains("material") && node["material"].is_string()) {
        const std::string material_name = node["material"].get<std::string>();
        const auto asset_it = assets.find(material_name);
        if (asset_it == assets.end()) {
            throw std::runtime_error("Unknown material asset: " + material_name);
        }
        auto material = std::dynamic_pointer_cast<Material>(asset_it->second);
        auto primitive_object = std::dynamic_pointer_cast<Primitive3D>(object);
        if (material && primitive_object) {
            primitive_object->get_mesh()->generate();
            primitive_object->get_mesh()->attach_material(material);
        }
    }

    if (node.contains("children") && node["children"].is_array()) {
        for (const auto& child_node : node["children"]) {
            object->add_child(create_object(child_node, assets, camera, primitive));
        }
    }

    return object;
}
}

Scene::Scene()
    : root(std::make_shared<Object>()),
      last_update(std::chrono::steady_clock::now()) {}

Scene::Scene(std::string filepath)
    : Scene() {
    if (filepath.empty()) {
        throw std::invalid_argument("Cannot load a scene from an empty filepath");
    }

    std::ifstream input(filepath);
    if (!input) throw std::runtime_error("Unable to open scene file: " + filepath);

    json data;
    input >> data;
    if (!data.is_object() || !data.contains("assets") || !data["assets"].is_object() ||
        !data.contains("root") || !data["root"].is_object()) {
        throw std::runtime_error("Invalid scene file: expected assets and root fields");
    }

    for (auto asset = data["assets"].begin(); asset != data["assets"].end(); ++asset) {
        if (!asset.value().is_object()) {
            throw std::runtime_error("Invalid scene asset: " + asset.key());
        }
        if (asset.value().value("class", "") == "Image" ||
            asset.value().value("class", "") == "Shader") {
            create_asset(asset.key(), asset.value(), assets);
        }
    }

    for (auto asset = data["assets"].begin(); asset != data["assets"].end(); ++asset) {
        if (asset.value().value("class", "") != "Material") continue;

        const auto& definition = asset.value();
        const std::string shader_name = definition.value("shader", "");
        const auto shader_it = assets.find(shader_name);
        if (shader_it == assets.end()) {
            throw std::runtime_error("Unknown shader asset '" + shader_name + "' for material '" + asset.key() + "'");
        }
        auto shader = std::dynamic_pointer_cast<Shader>(shader_it->second);
        if (!shader) throw std::runtime_error("Asset '" + shader_name + "' is not a Shader");

        auto material = std::make_shared<Material>(*shader);
        material->Instance::set("name", std::make_shared<Property>(asset.key()));

        if (definition.contains("textures") && definition["textures"].is_object()) {
            for (auto texture = definition["textures"].begin(); texture != definition["textures"].end(); ++texture) {
                if (!texture.value().is_string()) continue;
                const auto image_it = assets.find(texture.value().get<std::string>());
                if (image_it == assets.end()) {
                    throw std::runtime_error("Unknown texture asset '" + texture.value().get<std::string>() + "'");
                }
                auto image = std::dynamic_pointer_cast<Image>(image_it->second);
                if (!image) throw std::runtime_error("Texture asset is not an Image");
                material->setTexture(texture.key(), image->id(), 0);
            }
        }

        assets[asset.key()] = material;
    }

    root = create_object(data["root"], assets, camera, primitive);
}

void Scene::ready() {
    root->ready();
    last_update = std::chrono::steady_clock::now();
}

void Scene::update() {
    const auto now = std::chrono::steady_clock::now();
    const auto delta = std::chrono::duration<float>(now - last_update).count();
    last_update = now;
    root->update(delta);
}

void Scene::draw() {
    root->draw();
    if (primitive && camera) primitive->draw(*camera);
}
