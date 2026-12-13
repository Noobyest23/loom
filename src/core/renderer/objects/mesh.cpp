#include <mesh.h>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include "camera.h"

void Mesh::bind() {
    glBindVertexArray(VAO);
}

void Mesh::unbind() {
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void Mesh::generate() {
    unload_buffers();
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);


    glBindVertexArray(VAO);

    // generete the buffer data & assign it to the array
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GLfloat), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    link_attrib(0, 3, GL_FLOAT, 8 * sizeof(float), (void*)0);
    link_attrib(1, 3, GL_FLOAT, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    link_attrib(2, 2, GL_FLOAT, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    unbind();
}

void Mesh::draw(const Camera& cam) {
    bind();
    if (material) {
        try {
            material->get("model");
            material->set("model", Uniform(model));
            material->set("view", Uniform(cam.get_view()));
            material->set("projection", Uniform(cam.get_projection()));
        }
        catch (const std::exception& e) {
            std::cout << "Binding mvp on this mesh failed with error:\n" << e.what() << "drawing will continue without an mvp\n";
        }
        
        material->bind();
    }
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
    unbind();
}

void Mesh::unload_buffers() {
    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
    }
    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
    }
    if (EBO != 0) {
        glDeleteBuffers(1, &EBO);
    }
}

void Mesh::link_attrib(GLuint layout, GLuint numComponents, GLenum type, GLsizeiptr stride, void* offset) {
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(layout, numComponents, type, GL_FALSE, stride, offset);
    glEnableVertexAttribArray(layout);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::attach_material(std::shared_ptr<Material> material) {
    this->material = material;
}

void Mesh::free() {
    unload_buffers();
}

void Mesh::translate(glm::vec3 position) {
    model = glm::translate(model, position);
}

void Mesh::rotate(float degrees, glm::vec3 axis) {
    model = glm::rotate(model, glm::radians(degrees), axis);
}

void Mesh::scale(glm::vec3 factor) {
    model = glm::scale(model, factor);
}