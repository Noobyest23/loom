#ifndef LOOM_MESH_H
#define LOOM_MESH_H

#include <glad/glad.h>
#include <vector>
#include <memory>
#include "material.h"

class Camera;

class Mesh {
    public:
    
    Mesh(const std::vector<GLfloat>& vertices, const std::vector<GLuint>& indices) : vertices(vertices), indices(indices) {};

    void generate();
    void draw(const Camera& cam);
    void free();

    void bind();
    void unbind();

    void attach_material(std::shared_ptr<Material> material);

    void translate(glm::vec3 position);
    void rotate(float degrees, glm::vec3 axis);
    void scale(glm::vec3 factor);

    private:
    
    void unload_buffers();
    void link_attrib(GLuint layout, GLuint numComponents, GLenum type, GLsizeiptr stride, void* offset);

    GLuint VAO, VBO, EBO;
    std::vector<GLfloat> vertices;
    std::vector<GLuint> indices;
    std::shared_ptr<Material> material;

    glm::mat4 model = glm::mat4(1.0f);
};

#endif