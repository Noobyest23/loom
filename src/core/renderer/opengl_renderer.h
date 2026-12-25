#ifndef LOOM_OPENGL_RENDERER_H
#define LOOM_OPENGL_RENDERER_H

#include "renderer.h"

class Window;

// @export Core/OpenGLRenderer
/*
    <p><code>OpenGLRenderer</code> implements <a href="#core-renderer" data-page="core-renderer"><code>Renderer</code></a> using OpenGL (via GLAD), handling shader compilation, texture uploads, mesh VAO/VBO/EBO rendering, and material uniform reflection.</p>
*/
class OpenGLRenderer : public Renderer {
    public:

    explicit OpenGLRenderer(const Window& window);
    ~OpenGLRenderer() override = default;

    void clear(glm::vec3 clear_color) override;
    void resize(glm::ivec2 size) override;

    unsigned int upload_shader(const char* vertexSource, const char* fragmentSource) override;
    void bind_shader(unsigned int shader) override;
    void free_shader(unsigned int shader) override;
    void compile_shader_errors(unsigned int shader, const char* type);

    unsigned int upload_image(const char* path, bool flip_vertically,
                              int& width, int& height, int& channels) override;
    void bind_image(unsigned int texture, unsigned int unit) override;
    void unbind_image(unsigned int unit) override;
    void free_image(unsigned int texture) override;

    void upload_mesh(Mesh& mesh) override;
    void draw_mesh(Mesh& mesh, const Camera3D& camera, const glm::mat4& transform) override;
    void draw_mesh(Mesh& mesh, const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform) override;
    void free_mesh(Mesh& mesh) override;

    void reflect_material(Material& material) override;
    void set_material_uniform(Material& material, const std::string& name, const Uniform& value) override;
    void bind_material(Material& material) override;
};

#endif
