#ifndef LOOM_RENDERER_H
#define LOOM_RENDERER_H

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "../../instance/asset/image.h"
#include "../../instance/asset/mesh.h"
#include "../../instance/asset/material.h"
#include "../../instance/object/object_3d/camera_3d.h"

class Window;

class Shader;

class Renderer {
    public:

    Renderer(const Window& window);

    void clear(glm::vec3 clear_color);
    void resize(glm::ivec2 size);

    unsigned int upload_shader(const char* vertexSource, const char* fragmentSource);
    void bind_shader(unsigned int shader);
    void free_shader(unsigned int shader);
    void compile_shader_errors(unsigned int shader, const char* type);

    unsigned int upload_image(const char* path, bool flip_vertically,
                              int& width, int& height, int& channels);
    void bind_image(unsigned int texture, unsigned int unit);
    void unbind_image(unsigned int unit);
    void free_image(unsigned int texture);

    void upload_mesh(Mesh& mesh);
    void draw_mesh(Mesh& mesh, const Camera3D& camera);
    void draw_mesh(Mesh& mesh, const Camera3D& camera, const glm::mat4& transform);
    void free_mesh(Mesh& mesh);

    void reflect_material(Material& material);
    void set_material_uniform(Material& material, const std::string& name, const Uniform& value);
    void bind_material(Material& material);

    private:

    

};

#endif