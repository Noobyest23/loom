#ifndef LOOM_ASCII_RENDERER_H
#define LOOM_ASCII_RENDERER_H

#include "ascii_rasterizer.h"
#include "renderer.h"

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

class Window;

// @export Core/AsciiRenderer
/*
    <p><code>AsciiRenderer</code> implements <a href="#core-renderer" data-page="core-renderer"><code>Renderer</code></a> using a software <a href="#core-asciirasterizer" data-page="core-asciirasterizer"><code>AsciiRasterizer</code></a> that prints frames to a terminal output stream.</p>
*/
class AsciiRenderer : public Renderer {
    public:

    explicit AsciiRenderer(int width = 80, int height = 40, std::ostream& out = std::cout);
    explicit AsciiRenderer(const Window& window, int width = 80, int height = 40, std::ostream& out = std::cout);
    ~AsciiRenderer() override = default;

    void clear(glm::vec3 clear_color) override;
    void resize(glm::ivec2 size) override;

    unsigned int upload_shader(const char* vertexSource, const char* fragmentSource) override;
    void bind_shader(unsigned int shader) override;
    void free_shader(unsigned int shader) override;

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

    unsigned int register_texture(int width, int height, int channels, std::vector<unsigned char> pixels);

    void present() const;
    std::string get_frame() const { return rasterizer.to_string(); }

    AsciiRasterizer& get_rasterizer() { return rasterizer; }
    const AsciiRasterizer& get_rasterizer() const { return rasterizer; }

    void set_color_enabled(bool enabled) { rasterizer.set_color_enabled(enabled); }
    bool is_color_enabled() const { return rasterizer.is_color_enabled(); }

    void set_ansi_cursor_home(bool enabled) { rasterizer.set_ansi_cursor_home(enabled); }
    bool is_ansi_cursor_home_enabled() const { return rasterizer.is_ansi_cursor_home_enabled(); }

    void set_ramp(std::string ramp) { rasterizer.set_ramp(std::move(ramp)); }

    private:

    AsciiRasterizer rasterizer;
    std::ostream& out;

    unsigned int next_shader_id = 1;
    unsigned int active_shader = 0;

    unsigned int next_texture_id = 1;
    std::unordered_map<unsigned int, CpuTexture> textures;
    std::unordered_map<unsigned int, unsigned int> bound_textures;

    unsigned int next_mesh_id = 1;
};

#endif
