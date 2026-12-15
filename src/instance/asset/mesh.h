#ifndef LOOM_MESH_H
#define LOOM_MESH_H

#include <vector>
#include <memory>
#include "material.h"
#include "asset.h"

class Camera3D;

struct Vertex {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec2 uv;
};

class Mesh : public Asset {
    public:
    
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

    void generate();
    void draw(const Camera3D& cam);
    void draw(const Camera3D& cam, const glm::mat4& transform);
    void free();

    void bind();
    void unbind();

    void attach_material(std::shared_ptr<Material> material);

    protected:

    private:

    friend class Renderer;

    unsigned int VAO = 0, VBO = 0, EBO = 0;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::shared_ptr<Material> material;

};

#endif