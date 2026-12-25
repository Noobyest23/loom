#ifndef LOOM_MESH_H
#define LOOM_MESH_H

#include "asset.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

struct Vertex {
    glm::vec4 color{1.0f};
    glm::vec3 position{0.0f};
    glm::vec2 uv{0.0f};
};

struct FaceData {
    Vertex x;
    Vertex y;
    Vertex z;
    glm::vec3 wind_order{0.0f};
};

class Material;
class Camera3D;

class Mesh : public Asset {
    public:

    Mesh() = default;
    Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices);
    explicit Mesh(std::string file);
    ~Mesh() override;

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    std::string get_class_name() override { return "Mesh"; }

    void add_face(FaceData face);

    void upload();
    void draw(const Camera3D& camera, const glm::mat4& transform = glm::mat4(1.0f));
    void draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform = glm::mat4(1.0f));
    void free();

    void attach_material(std::shared_ptr<Material> material);
    std::shared_ptr<Material> get_material() const { return material; }

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    uint32_t vao = 0;
    uint32_t vbo = 0;
    uint32_t ebo = 0;

    std::shared_ptr<Material> material;

    protected:

    json on_save() override;
    void on_load(json& data) override;
};

#endif