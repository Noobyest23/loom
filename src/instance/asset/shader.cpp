#include "shader.h"
#include <iostream>
#include "../../utils.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

Shader::Shader()
    : vertex_file(std::make_shared<Property>(std::string{})),
      fragment_file(std::make_shared<Property>(std::string{})) {
    properties.emplace("vertex_file", vertex_file);
    properties.emplace("fragment_file", fragment_file);
}

Shader::Shader(const char* vertexFile, const char* fragmentFile)
    : Shader() {
    *vertex_file = std::string(vertexFile ? vertexFile : "");
    *fragment_file = std::string(fragmentFile ? fragmentFile : "");

    std::string vertexCode = get_file_contents(vertexFile);
    std::string fragmentCode = get_file_contents(fragmentFile);
    
    Engine* inst = Engine::get_instance();
    shader_id = inst->renderer->upload_shader(vertexCode.c_str(), fragmentCode.c_str());
}

void Shader::bind() {
    Engine* inst = Engine::get_instance();
    inst->renderer->bind_shader(shader_id);
}

void Shader::free() {
    Engine* inst = Engine::get_instance();
    inst->renderer->free_shader(shader_id);
}

unsigned int Shader::id() const {
    return shader_id;
}