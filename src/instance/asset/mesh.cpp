#include "mesh.h"

#include "material.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

#include <glm/geometric.hpp>
#include <utility>

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices)
    : vertices(std::move(vertices)),
      indices(std::move(indices)) {}

Mesh::Mesh(std::string file) {
    filepath = std::move(file);
    load();
}

Mesh::~Mesh() {
    free();
}

Mesh::Mesh(Mesh&& other) noexcept
    : Asset(std::move(other)),
      vertices(std::move(other.vertices)),
      indices(std::move(other.indices)),
      vao(std::exchange(other.vao, 0)),
      vbo(std::exchange(other.vbo, 0)),
      ebo(std::exchange(other.ebo, 0)),
      material(std::move(other.material)) {}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        free();
        Asset::operator=(std::move(other));
        vertices = std::move(other.vertices);
        indices = std::move(other.indices);
        vao = std::exchange(other.vao, 0);
        vbo = std::exchange(other.vbo, 0);
        ebo = std::exchange(other.ebo, 0);
        material = std::move(other.material);
    }
    return *this;
}

void Mesh::add_face(FaceData face) {
    if (glm::dot(face.wind_order, face.wind_order) > 0.0f) {
        const glm::vec3 normal = glm::cross(
            face.y.position - face.x.position,
            face.z.position - face.x.position);
        if (glm::dot(normal, face.wind_order) < 0.0f) {
            std::swap(face.y, face.z);
        }
    }

    const uint32_t base_index = static_cast<uint32_t>(vertices.size());
    vertices.push_back(face.x);
    vertices.push_back(face.y);
    vertices.push_back(face.z);
    indices.push_back(base_index);
    indices.push_back(base_index + 1);
    indices.push_back(base_index + 2);
}

void Mesh::upload() {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->upload_mesh(*this);
    }
}

void Mesh::draw(const Camera3D& camera, const glm::mat4& transform) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->draw_mesh(*this, camera, transform);
    }
}

void Mesh::draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform) {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->draw_mesh(*this, view, projection, transform);
    }
}

void Mesh::free() {
    if ((vao != 0 || vbo != 0 || ebo != 0) &&
        Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->free_mesh(*this);
    }
    vao = vbo = ebo = 0;
}

void Mesh::attach_material(std::shared_ptr<Material> new_material) {
    material = std::move(new_material);
}

json Mesh::on_save() {
    json data = Asset::on_save();

    json verts = json::array();
    for (const auto& v : vertices) {
        verts.push_back({
            {"color", {v.color.r, v.color.g, v.color.b, v.color.a}},
            {"position", {v.position.x, v.position.y, v.position.z}},
            {"uv", {v.uv.x, v.uv.y}}
        });
    }

    data["vertices"] = std::move(verts);
    data["indices"] = indices;
    return data;
}

void Mesh::on_load(json& data) {
    Asset::on_load(data);

    vertices.clear();
    indices.clear();

    if (data.contains("vertices") && data["vertices"].is_array()) {
        vertices.reserve(data["vertices"].size());
        for (const auto& item : data["vertices"]) {
            Vertex v;
            if (item.contains("color") && item["color"].is_array() && item["color"].size() == 4) {
                v.color = glm::vec4(
                    item["color"][0].get<float>(),
                    item["color"][1].get<float>(),
                    item["color"][2].get<float>(),
                    item["color"][3].get<float>());
            }
            if (item.contains("position") && item["position"].is_array() && item["position"].size() == 3) {
                v.position = glm::vec3(
                    item["position"][0].get<float>(),
                    item["position"][1].get<float>(),
                    item["position"][2].get<float>());
            }
            if (item.contains("uv") && item["uv"].is_array() && item["uv"].size() == 2) {
                v.uv = glm::vec2(
                    item["uv"][0].get<float>(),
                    item["uv"][1].get<float>());
            }
            vertices.push_back(v);
        }
    }

    if (data.contains("indices") && data["indices"].is_array()) {
        indices.reserve(data["indices"].size());
        for (const auto& idx : data["indices"]) {
            indices.push_back(idx.get<uint32_t>());
        }
    }
}
