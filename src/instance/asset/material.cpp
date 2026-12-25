#include "material.h"

#include "image.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace {
template <typename Vec>
json vec_to_json(const Vec& v) {
    json arr = json::array();
    for (int i = 0; i < Vec::length(); ++i) {
        arr.push_back(v[i]);
    }
    return arr;
}

template <typename Vec>
Vec json_to_vec(const json& arr) {
    if (!arr.is_array() || static_cast<int>(arr.size()) != Vec::length()) {
        throw std::runtime_error("Invalid vector uniform array size");
    }
    Vec v{};
    for (int i = 0; i < Vec::length(); ++i) {
        v[i] = arr[i].get<typename Vec::value_type>();
    }
    return v;
}

template <typename Mat>
json mat_to_json(const Mat& m) {
    json arr = json::array();
    const float* ptr = glm::value_ptr(m);
    const int count = Mat::length() * Mat::col_type::length();
    for (int i = 0; i < count; ++i) {
        arr.push_back(ptr[i]);
    }
    return arr;
}

template <typename Mat>
Mat json_to_mat(const json& arr) {
    const int count = Mat::length() * Mat::col_type::length();
    if (!arr.is_array() || static_cast<int>(arr.size()) != count) {
        throw std::runtime_error("Invalid matrix uniform array size");
    }
    Mat m{};
    float* ptr = glm::value_ptr(m);
    for (int i = 0; i < count; ++i) {
        ptr[i] = arr[i].get<float>();
    }
    return m;
}

json uniform_to_json(const Uniform& value) {
    return std::visit([](const auto& v) -> json {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int>) return {{"type", "int"}, {"value", v}};
        else if constexpr (std::is_same_v<T, unsigned int>) return {{"type", "uint"}, {"value", v}};
        else if constexpr (std::is_same_v<T, float>) return {{"type", "float"}, {"value", v}};
        else if constexpr (std::is_same_v<T, glm::ivec2>) return {{"type", "ivec2"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::ivec3>) return {{"type", "ivec3"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::ivec4>) return {{"type", "ivec4"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::uvec2>) return {{"type", "uvec2"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::uvec3>) return {{"type", "uvec3"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::uvec4>) return {{"type", "uvec4"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::vec2>) return {{"type", "vec2"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::vec3>) return {{"type", "vec3"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::vec4>) return {{"type", "vec4"}, {"value", vec_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat2>) return {{"type", "mat2"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat3>) return {{"type", "mat3"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat4>) return {{"type", "mat4"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat2x3>) return {{"type", "mat2x3"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat2x4>) return {{"type", "mat2x4"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat3x2>) return {{"type", "mat3x2"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat3x4>) return {{"type", "mat3x4"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat4x2>) return {{"type", "mat4x2"}, {"value", mat_to_json(v)}};
        else if constexpr (std::is_same_v<T, glm::mat4x3>) return {{"type", "mat4x3"}, {"value", mat_to_json(v)}};
    }, value);
}

Uniform json_to_uniform(const json& entry) {
    const std::string type = entry.at("type").get<std::string>();
    const json& value = entry.at("value");

    if (type == "int") return value.get<int>();
    if (type == "uint") return value.get<unsigned int>();
    if (type == "float") return value.get<float>();
    if (type == "ivec2") return json_to_vec<glm::ivec2>(value);
    if (type == "ivec3") return json_to_vec<glm::ivec3>(value);
    if (type == "ivec4") return json_to_vec<glm::ivec4>(value);
    if (type == "uvec2") return json_to_vec<glm::uvec2>(value);
    if (type == "uvec3") return json_to_vec<glm::uvec3>(value);
    if (type == "uvec4") return json_to_vec<glm::uvec4>(value);
    if (type == "vec2") return json_to_vec<glm::vec2>(value);
    if (type == "vec3") return json_to_vec<glm::vec3>(value);
    if (type == "vec4") return json_to_vec<glm::vec4>(value);
    if (type == "mat2") return json_to_mat<glm::mat2>(value);
    if (type == "mat3") return json_to_mat<glm::mat3>(value);
    if (type == "mat4") return json_to_mat<glm::mat4>(value);
    if (type == "mat2x3") return json_to_mat<glm::mat2x3>(value);
    if (type == "mat2x4") return json_to_mat<glm::mat2x4>(value);
    if (type == "mat3x2") return json_to_mat<glm::mat3x2>(value);
    if (type == "mat3x4") return json_to_mat<glm::mat3x4>(value);
    if (type == "mat4x2") return json_to_mat<glm::mat4x2>(value);
    if (type == "mat4x3") return json_to_mat<glm::mat4x3>(value);

    throw std::runtime_error("Unknown uniform type: " + type);
}
}

Material::Material(std::shared_ptr<Shader> shader)
    : shader(std::move(shader)) {
    reflect();
}

Material::Material(std::string file) {
    filepath = std::move(file);
    load();
}

void Material::set_shader(std::shared_ptr<Shader> new_shader) {
    shader = std::move(new_shader);
    reflect();
}

void Material::reflect() {
    if (shader && shader->id() != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->reflect_material(*this);
    }
}

void Material::set(const std::string& name, const Uniform& value) {
    uniforms.insert_or_assign(name, value);
    if (shader && shader->id() != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->set_material_uniform(*this, name, value);
    }
}

void Material::set_texture(const std::string& name, unsigned int texture, unsigned int target) {
    textures.insert_or_assign(name, TextureBinding{texture, target});
}

void Material::set_texture(const std::string& name, const Image& image, unsigned int target) {
    set_texture(name, image.id(), target);
}

void Material::bind() {
    if (shader && shader->id() != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->bind_material(*this);
    }
}

bool Material::has(const std::string& name) const {
    return uniforms.find(name) != uniforms.end();
}

Uniform Material::get(const std::string& name) const {
    const auto it = uniforms.find(name);
    if (it == uniforms.end()) {
        throw std::out_of_range("Uniform not found: " + name);
    }
    return it->second;
}

json Material::on_save() {
    json data = Asset::on_save();
    if (shader) {
        data["shader"] = {
            {"vertex_file", shader->get_vertex_file()},
            {"fragment_file", shader->get_fragment_file()}
        };
    }

    json uniform_json = json::object();
    for (const auto& [name, value] : uniforms) {
        uniform_json[name] = uniform_to_json(value);
    }
    data["uniforms"] = std::move(uniform_json);
    return data;
}

void Material::on_load(json& data) {
    Asset::on_load(data);

    if (data.contains("shader") && data["shader"].is_object()) {
        const auto& shader_data = data["shader"];
        const std::string vertex_file = shader_data.value("vertex_file", "");
        const std::string fragment_file = shader_data.value("fragment_file", "");
        if (!vertex_file.empty() && !fragment_file.empty()) {
            shader = std::make_shared<Shader>(vertex_file, fragment_file);
            reflect();
        }
    }

    if (data.contains("uniforms") && data["uniforms"].is_object()) {
        for (auto it = data["uniforms"].begin(); it != data["uniforms"].end(); ++it) {
            if (it.value().is_object() && it.value().contains("type") && it.value().contains("value")) {
                set(it.key(), json_to_uniform(it.value()));
            }
        }
    }
}
