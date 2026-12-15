#include "material.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

#include <stdexcept>

Material::Material(Shader shader)
    : shader(std::move(shader)) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->reflect_material(*this);
    }
}

void Material::set(const std::string& name, const Uniform& value) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->set_material_uniform(*this, name, value);
    }
}

void Material::setTexture(const std::string& name, unsigned int texture, unsigned int target) {
    textures.insert_or_assign(name, TextureBinding{texture, target});
}

void Material::bind() {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->bind_material(*this);
    }
}

Uniform Material::get(const std::string& name) const {
    const auto it = uniforms.find(name);
    if (it == uniforms.end()) {
        throw std::out_of_range("Uniform not found: " + name);
    }
    return it->second;
}
