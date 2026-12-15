#include "mesh.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"
#include "../object/object_3d/camera_3d.h"

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : vertices(vertices), indices(indices) {}

void Mesh::generate() {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->upload_mesh(*this);
    }
}

void Mesh::draw(const Camera3D& camera) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->draw_mesh(*this, camera);
    }
}

void Mesh::draw(const Camera3D& camera, const glm::mat4& transform) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->draw_mesh(*this, camera, transform);
    }
}

void Mesh::bind() {
    // The renderer owns GPU resource binding.
}

void Mesh::unbind() {
    // The renderer owns GPU resource binding.
}

void Mesh::attach_material(std::shared_ptr<Material> material) {
    this->material = std::move(material);
}

void Mesh::free() {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->free_mesh(*this);
    }
}
