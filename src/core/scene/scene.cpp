#include "scene.h"

#include "../../core/input/input_event.h"
#include "../../core/scripting/silk_runtime.h"
#include "../../instance/asset/asset.h"
#include "../../instance/asset/image.h"
#include "../../instance/asset/material.h"
#include "../../instance/asset/mesh.h"
#include "../../instance/asset/shader.h"
#include "../../instance/instance.h"
#include "../../instance/object/object.h"
#include "../../instance/object/object_2d/camera_2d.h"
#include "../../instance/object/object_2d/object_2d.h"
#include "../../instance/object/object_2d/sprite_2d.h"
#include "../../instance/object/object_3d/camera_3d.h"
#include "../../instance/object/object_3d/object_3d.h"
#include "../../instance/object/object_3d/primitive_3d.h"
#include "../../utils.h"

#include <json.hpp>

#include <fstream>
#include <optional>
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

std::optional<glm::vec4> read_vec4(const json& value) {
    if (!value.is_array() || value.size() != 4) return std::nullopt;
    return glm::vec4(value[0].get<float>(), value[1].get<float>(),
                     value[2].get<float>(), value[3].get<float>());
}

std::optional<PropertyValue> property_from_json(
    const json& value,
    const std::unordered_map<std::string, std::shared_ptr<Instance>>& assets) {
    if (value.is_null()) return PropertyValue{std::monostate{}};
    if (value.is_boolean()) return PropertyValue{value.get<bool>()};
    if (value.is_number_integer()) return PropertyValue{value.get<int>()};
    if (value.is_number_float()) return PropertyValue{value.get<float>()};
    if (value.is_string()) return PropertyValue{value.get<std::string>()};
    if (value.is_object() && value.contains("asset") && value["asset"].is_string()) {
        const auto it = assets.find(value["asset"].get<std::string>());
        if (it != assets.end()) {
            return PropertyValue{it->second};
        }
        return PropertyValue{std::monostate{}};
    }
    return std::nullopt;
}

void apply_generic_properties(
    Instance& instance,
    const json& properties,
    const std::unordered_map<std::string, std::shared_ptr<Instance>>& assets) {
    if (!properties.is_object()) return;
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        if (it.key() == "filepath" || it.key() == "script" || it.key() == "name" ||
            it.key() == "type" || it.key() == "fov" || it.key() == "near" ||
            it.key() == "far" || it.key() == "aspect_ratio" || it.key() == "left" ||
            it.key() == "right" || it.key() == "bottom" || it.key() == "top" ||
            it.key() == "size" || it.key() == "origin" || it.key() == "color" ||
            it.key() == "flip_x" || it.key() == "flip_y" || it.key() == "texture" ||
            it.key() == "material") {
            continue;
        }
        if (auto value = property_from_json(it.value(), assets)) {
            instance.set_property(it.key(), *value);
        }
    }
}

void apply_transform_3d(Object3D& object, const json& node) {
    if (node.contains("position")) {
        if (auto value = read_vec3(node["position"])) object.set_position(*value);
    }
    if (node.contains("rotation")) {
        if (auto value = read_vec3(node["rotation"])) object.set_rotation(*value);
    }
    if (node.contains("scale")) {
        if (auto value = read_vec3(node["scale"])) object.set_scale(*value);
    }
}

void apply_transform_2d(Object2D& object, const json& node) {
    if (node.contains("position")) {
        if (auto value = read_vec2(node["position"])) object.set_position(*value);
    }
    if (node.contains("rotation") && node["rotation"].is_number()) {
        object.set_rotation(node["rotation"].get<float>());
    }
    if (node.contains("scale")) {
        if (auto value = read_vec2(node["scale"])) object.set_scale(*value);
    }
}

std::string resolve_script_class(const std::string& script_path,
                                 const std::shared_ptr<SilkRuntime>& runtime) {
    const std::string source = get_file_contents(script_path.c_str());
    const ScriptClassInfo info = SilkRuntime::preprocess_script(source, script_path);
    if (info.class_name.empty()) {
        throw std::runtime_error("Script '" + script_path + "' must declare @class_name");
    }
    if (!runtime->has_script_class(info.class_name)) {
        runtime->register_script(source, script_path);
    }
    return info.class_name;
}

std::shared_ptr<Instance> create_asset(
    const std::string& name,
    const json& data,
    const std::shared_ptr<SilkRuntime>& runtime,
    std::unordered_map<std::string, std::shared_ptr<Instance>>& assets) {
    if (!data.is_object() || !data.contains("class") || !data["class"].is_string()) {
        throw std::runtime_error("Invalid scene asset '" + name + "': expected class");
    }

    const std::string type = data["class"].get<std::string>();
    const json& properties = data.value("properties", json::object());
    std::shared_ptr<Instance> asset;

    if (type == "Image") {
        const std::string path = properties.value("filepath", "");
        const bool flip = properties.value("flip_vertically", true);
        asset = std::make_shared<Image>(path, flip);
    } else if (type == "Shader") {
        const std::string vertex = properties.value("vertex_file", "");
        const std::string fragment = properties.value("fragment_file", "");
        asset = std::make_shared<Shader>(vertex, fragment);
    } else if (type == "Material") {
        return nullptr;
    } else if (type == "Mesh") {
        const std::string path = properties.value("filepath", "");
        asset = path.empty() ? std::make_shared<Mesh>() : std::make_shared<Mesh>(path);
    } else if (data.contains("script") && data["script"].is_string()) {
        const std::string script_class = resolve_script_class(data["script"].get<std::string>(), runtime);
        asset = Instance::create(script_class);
    } else if (Instance::is_class_registered(type)) {
        asset = Instance::create(type);
    } else {
        throw std::runtime_error("Unknown scene asset class '" + type + "' for '" + name + "'");
    }

    if (auto asset_ptr = std::dynamic_pointer_cast<Asset>(asset)) {
        if (properties.contains("filepath") && properties["filepath"].is_string() &&
            asset_ptr->get_filepath().empty()) {
            asset_ptr->set_filepath(properties["filepath"].get<std::string>());
        }
    }

    asset->set_property("name", name);
    apply_generic_properties(*asset, properties, assets);

    assets[name] = asset;
    return asset;
}

std::shared_ptr<Object> create_object(
    const json& node,
    const std::shared_ptr<SilkRuntime>& runtime,
    std::unordered_map<std::string, std::shared_ptr<Instance>>& assets,
    std::shared_ptr<Camera3D>& camera_3d,
    std::shared_ptr<Camera2D>& camera_2d,
    std::vector<std::shared_ptr<Primitive3D>>& primitives_3d,
    std::vector<std::shared_ptr<Sprite2D>>& sprites_2d) {
    if (!node.is_object()) {
        throw std::runtime_error("Invalid scene object node");
    }

    const json& properties = node.contains("properties") && node["properties"].is_object()
                                 ? node["properties"]
                                 : json::object();

    std::string type = node.value("class", "Object");
    if (node.contains("script") && node["script"].is_string()) {
        type = resolve_script_class(node["script"].get<std::string>(), runtime);
    } else if (properties.contains("script") && properties["script"].is_string()) {
        type = resolve_script_class(properties["script"].get<std::string>(), runtime);
    }

    std::shared_ptr<Object> object;
    if (type == "Object") {
        object = std::make_shared<Object>();
    } else if (type == "Object2D") {
        object = std::make_shared<Object2D>();
    } else if (type == "Object3D") {
        object = std::make_shared<Object3D>();
    } else if (type == "Camera2D") {
        auto created = std::make_shared<Camera2D>();
        camera_2d = created;
        object = created;
    } else if (type == "Camera3D") {
        auto created = std::make_shared<Camera3D>();
        camera_3d = created;
        object = created;
    } else if (type == "Primitive3D") {
        Primitive3D::Type primitive_type = Primitive3D::Type::Cube;
        if (properties.contains("type")) {
            primitive_type = read_primitive_type(properties["type"]);
        }
        auto created = std::make_shared<Primitive3D>(primitive_type);
        primitives_3d.push_back(created);
        object = created;
    } else if (type == "Sprite2D") {
        auto created = std::make_shared<Sprite2D>();
        sprites_2d.push_back(created);
        object = created;
    } else if (Instance::is_class_registered(type)) {
        auto created = Instance::create(type);
        object = std::dynamic_pointer_cast<Object>(created);
        if (!object) {
            throw std::runtime_error("Scene class '" + type + "' does not derive from Object");
        }
        if (auto cam3d = std::dynamic_pointer_cast<Camera3D>(object)) camera_3d = cam3d;
        if (auto cam2d = std::dynamic_pointer_cast<Camera2D>(object)) camera_2d = cam2d;
        if (auto prim3d = std::dynamic_pointer_cast<Primitive3D>(object)) primitives_3d.push_back(prim3d);
        if (auto spr2d = std::dynamic_pointer_cast<Sprite2D>(object)) sprites_2d.push_back(spr2d);
    } else {
        throw std::runtime_error("Unknown scene object class: " + type);
    }

    if (node.contains("name") && node["name"].is_string()) {
        object->rename(node["name"].get<std::string>());
    } else if (properties.contains("name") && properties["name"].is_string()) {
        object->rename(properties["name"].get<std::string>());
    }

    if (auto cam3d = std::dynamic_pointer_cast<Camera3D>(object)) {
        if (properties.contains("fov") && properties["fov"].is_number()) {
            cam3d->set_fov(properties["fov"].get<float>());
        }
        const float near_plane = properties.value("near", cam3d->get_near());
        const float far_plane = properties.value("far", cam3d->get_far());
        if (properties.contains("near") || properties.contains("far")) {
            cam3d->set_clipping_planes(near_plane, far_plane);
        }
        if (properties.contains("aspect_ratio") && properties["aspect_ratio"].is_number()) {
            cam3d->set_aspect_ratio(properties["aspect_ratio"].get<float>());
        }
    }

    if (auto cam2d = std::dynamic_pointer_cast<Camera2D>(object)) {
        if (properties.contains("left") || properties.contains("right") ||
            properties.contains("bottom") || properties.contains("top")) {
            cam2d->set_bounds(
                properties.value("left", cam2d->get_left()),
                properties.value("right", cam2d->get_right()),
                properties.value("bottom", cam2d->get_bottom()),
                properties.value("top", cam2d->get_top()));
        }
    }

    if (auto sprite = std::dynamic_pointer_cast<Sprite2D>(object)) {
        if (properties.contains("size")) {
            if (auto v = read_vec2(properties["size"])) sprite->set_size(*v);
        }
        if (properties.contains("origin")) {
            if (auto v = read_vec2(properties["origin"])) sprite->set_origin(*v);
        }
        if (properties.contains("color")) {
            if (auto v = read_vec4(properties["color"])) sprite->set_color(*v);
        }
        if (properties.contains("flip_x") && properties["flip_x"].is_boolean()) {
            sprite->set_flip_x(properties["flip_x"].get<bool>());
        }
        if (properties.contains("flip_y") && properties["flip_y"].is_boolean()) {
            sprite->set_flip_y(properties["flip_y"].get<bool>());
        }
        if (properties.contains("texture") && properties["texture"].is_string()) {
            const std::string tex_name = properties["texture"].get<std::string>();
            const auto asset_it = assets.find(tex_name);
            if (asset_it == assets.end()) {
                throw std::runtime_error("Unknown texture asset: " + tex_name);
            }
            if (auto img = std::dynamic_pointer_cast<Image>(asset_it->second)) {
                sprite->set_texture(img);
            }
        }
    }

    apply_generic_properties(*object, properties, assets);

    if (auto object3d = std::dynamic_pointer_cast<Object3D>(object)) {
        apply_transform_3d(*object3d, node);
    } else if (auto object2d = std::dynamic_pointer_cast<Object2D>(object)) {
        apply_transform_2d(*object2d, node);
    }

    const std::string material_name =
        node.contains("material") && node["material"].is_string()
            ? node["material"].get<std::string>()
            : (properties.contains("material") && properties["material"].is_string()
                   ? properties["material"].get<std::string>()
                   : std::string{});

    if (!material_name.empty()) {
        const auto asset_it = assets.find(material_name);
        if (asset_it == assets.end()) {
            throw std::runtime_error("Unknown material asset: " + material_name);
        }
        auto material = std::dynamic_pointer_cast<Material>(asset_it->second);
        if (material) {
            if (auto prim = std::dynamic_pointer_cast<Primitive3D>(object); prim && prim->get_mesh()) {
                prim->get_mesh()->upload();
                prim->get_mesh()->attach_material(material);
            } else if (auto sprite = std::dynamic_pointer_cast<Sprite2D>(object)) {
                sprite->set_material(material);
            }
        }
    } else if (auto prim = std::dynamic_pointer_cast<Primitive3D>(object); prim && prim->get_mesh()) {
        prim->get_mesh()->upload();
    }

    if (node.contains("children") && node["children"].is_array()) {
        for (const auto& child_node : node["children"]) {
            object->add_child(create_object(
                child_node, runtime, assets, camera_3d, camera_2d, primitives_3d, sprites_2d));
        }
    }

    return object;
}
} // namespace

Scene::Scene()
    : root(std::make_shared<Object>()),
      last_update(std::chrono::steady_clock::now()) {}

Scene::Scene(std::string filepath)
    : Scene() {
    if (filepath.empty()) {
        throw std::invalid_argument("Cannot load a scene from an empty filepath");
    }

    std::ifstream input(filepath);
    if (!input) {
        throw std::runtime_error("Unable to open scene file: " + filepath);
    }

    json data;
    input >> data;
    if (!data.is_object() || !data.contains("root") || !data["root"].is_object()) {
        throw std::runtime_error("Invalid scene file: expected root object");
    }

    auto runtime = SilkRuntime::global();

    if (data.contains("assets") && data["assets"].is_object()) {
        const auto& asset_defs = data["assets"];

        for (auto it = asset_defs.begin(); it != asset_defs.end(); ++it) {
            if (!it.value().is_object()) {
                throw std::runtime_error("Invalid scene asset: " + it.key());
            }
            if (it.value().value("class", "") != "Material") {
                create_asset(it.key(), it.value(), runtime, assets);
            }
        }

        for (auto it = asset_defs.begin(); it != asset_defs.end(); ++it) {
            if (it.value().value("class", "") != "Material") continue;

            const auto& definition = it.value();
            std::shared_ptr<Shader> shader;
            if (definition.contains("shader") && definition["shader"].is_string()) {
                const std::string shader_name = definition["shader"].get<std::string>();
                const auto shader_it = assets.find(shader_name);
                if (shader_it == assets.end()) {
                    throw std::runtime_error(
                        "Unknown shader asset '" + shader_name + "' for material '" + it.key() + "'");
                }
                shader = std::dynamic_pointer_cast<Shader>(shader_it->second);
                if (!shader) {
                    throw std::runtime_error("Asset '" + shader_name + "' is not a Shader");
                }
            }

            auto material = shader ? std::make_shared<Material>(shader) : std::make_shared<Material>();
            material->set_property("name", it.key());

            if (definition.contains("textures") && definition["textures"].is_object()) {
                for (auto tex = definition["textures"].begin(); tex != definition["textures"].end(); ++tex) {
                    if (!tex.value().is_string()) continue;
                    const std::string image_name = tex.value().get<std::string>();
                    const auto image_it = assets.find(image_name);
                    if (image_it == assets.end()) {
                        throw std::runtime_error("Unknown texture asset '" + image_name + "'");
                    }
                    auto image = std::dynamic_pointer_cast<Image>(image_it->second);
                    if (!image) {
                        throw std::runtime_error("Texture asset '" + image_name + "' is not an Image");
                    }
                    material->set_texture(tex.key(), image->id(), 0);
                }
            }

            assets[it.key()] = material;
        }
    }

    root = create_object(data["root"], runtime, assets, camera_3d, camera_2d, primitives_3d, sprites_2d);
}

void Scene::ready() {
    if (root) {
        root->ready();
    }
    last_update = std::chrono::steady_clock::now();
}

void Scene::update() {
    const auto now = std::chrono::steady_clock::now();
    const auto delta = std::chrono::duration<float>(now - last_update).count();
    last_update = now;
    update(delta);
}

void Scene::update(float delta) {
    if (root) {
        root->update(delta);
    }
}

void Scene::draw() {
    if (camera_3d) {
        for (const auto& primitive : primitives_3d) {
            if (primitive) {
                primitive->draw(*camera_3d);
            }
        }
    }
    if (camera_2d) {
        for (const auto& sprite : sprites_2d) {
            if (sprite) {
                sprite->draw(*camera_2d);
            }
        }
    }
}

void Scene::input_event(const InputEvent& event) {
    if (root) {
        root->input(event);
    }
}

std::shared_ptr<Instance> Scene::get_asset(const std::string& name) const {
    const auto it = assets.find(name);
    return it == assets.end() ? nullptr : it->second;
}
