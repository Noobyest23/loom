#include "shader.h"

#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"
#include "../../utils.h"

#include <utility>

Shader::Shader(std::string vertex_file, std::string fragment_file)
    : vertex_file(std::move(vertex_file)),
      fragment_file(std::move(fragment_file)) {
    upload();
}

Shader::Shader(std::string file) {
    filepath = std::move(file);
    load();
}

Shader::~Shader() {
    free();
}

Shader::Shader(Shader&& other) noexcept
    : Asset(std::move(other)),
      shader_id(std::exchange(other.shader_id, 0)),
      vertex_file(std::move(other.vertex_file)),
      fragment_file(std::move(other.fragment_file)),
      vertex_code(std::move(other.vertex_code)),
      fragment_code(std::move(other.fragment_code)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        free();
        Asset::operator=(std::move(other));
        shader_id = std::exchange(other.shader_id, 0);
        vertex_file = std::move(other.vertex_file);
        fragment_file = std::move(other.fragment_file);
        vertex_code = std::move(other.vertex_code);
        fragment_code = std::move(other.fragment_code);
    }
    return *this;
}

void Shader::upload() {
    if (vertex_file.empty() || fragment_file.empty()) {
        return;
    }

    vertex_code = get_file_contents(vertex_file.c_str());
    fragment_code = get_file_contents(fragment_file.c_str());

    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        free();
        shader_id = Engine::get_instance()->renderer->upload_shader(
            vertex_code.c_str(), fragment_code.c_str());
    }
}

void Shader::load_sources(std::string vertex_path, std::string fragment_path) {
    vertex_file = std::move(vertex_path);
    fragment_file = std::move(fragment_path);
    upload();
}

void Shader::bind() const {
    if (shader_id != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->bind_shader(shader_id);
    }
}

void Shader::free() {
    if (shader_id != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->free_shader(shader_id);
        shader_id = 0;
    }
}

json Shader::on_save() {
    json data = Asset::on_save();
    data["vertex_file"] = vertex_file;
    data["fragment_file"] = fragment_file;
    return data;
}

void Shader::on_load(json& data) {
    Asset::on_load(data);
    if (data.contains("vertex_file") && data["vertex_file"].is_string()) {
        vertex_file = data["vertex_file"].get<std::string>();
    }
    if (data.contains("fragment_file") && data["fragment_file"].is_string()) {
        fragment_file = data["fragment_file"].get<std::string>();
    }
    upload();
}
