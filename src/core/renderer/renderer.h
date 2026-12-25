#ifndef LOOM_RENDERER_H
#define LOOM_RENDERER_H

#include "../../instance/asset/material.h"

#include <glm/glm.hpp>
#include <string>

class Mesh;
class Camera3D;

// @export Core/Renderer
/*
    <p><code>Renderer</code> defines the abstract rendering backend interface for viewport management, framebuffer clearing, shader compilation, texture uploads, mesh rendering, and material uniform reflection.</p>
*/
class Renderer {
    public:

    virtual ~Renderer() = default;

    virtual void clear(glm::vec3 clear_color) = 0;
    virtual void resize(glm::ivec2 size) = 0;

    virtual unsigned int upload_shader(const char* vertexSource, const char* fragmentSource) = 0;
    virtual void bind_shader(unsigned int shader) = 0;
    virtual void free_shader(unsigned int shader) = 0;

    virtual unsigned int upload_image(const char* path, bool flip_vertically,
                                      int& width, int& height, int& channels) = 0;
    virtual void bind_image(unsigned int texture, unsigned int unit) = 0;
    virtual void unbind_image(unsigned int unit) = 0;
    virtual void free_image(unsigned int texture) = 0;

    virtual void upload_mesh(Mesh& mesh) = 0;
    virtual void draw_mesh(Mesh& mesh, const Camera3D& camera, const glm::mat4& transform) = 0;
    virtual void draw_mesh(Mesh& mesh, const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform) = 0;
    virtual void free_mesh(Mesh& mesh) = 0;

    virtual void reflect_material(Material& material) = 0;
    virtual void set_material_uniform(Material& material, const std::string& name, const Uniform& value) = 0;
    virtual void bind_material(Material& material) = 0;
};

#endif
