#ifndef LOOM_ASCII_RASTERIZER_H
#define LOOM_ASCII_RASTERIZER_H

#include "../../instance/asset/mesh.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>

struct CpuTexture {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> pixels;

    glm::vec4 sample(glm::vec2 uv) const;
};

class AsciiRasterizer {
    public:

    explicit AsciiRasterizer(int width = 80, int height = 40);

    void resize(int width, int height);
    void clear(glm::vec3 clear_color = glm::vec3(0.0f));

    void draw_indexed(const std::vector<Vertex>& vertices,
                      const std::vector<uint32_t>& indices,
                      const glm::mat4& view,
                      const glm::mat4& projection,
                      const glm::mat4& model,
                      const CpuTexture* texture = nullptr);

    void set_ramp(std::string ramp);
    const std::string& get_ramp() const { return ramp; }

    void set_color_enabled(bool enabled) { color_enabled = enabled; }
    bool is_color_enabled() const { return color_enabled; }

    void set_ansi_cursor_home(bool enabled) { ansi_cursor_home = enabled; }
    bool is_ansi_cursor_home_enabled() const { return ansi_cursor_home; }

    void set_cull_back_faces(bool enabled) { cull_back_faces = enabled; }
    bool is_culling_back_faces() const { return cull_back_faces; }

    int get_width() const { return width; }
    int get_height() const { return height; }

    glm::vec3 get_pixel(int x, int y) const;
    float get_depth(int x, int y) const;

    std::string to_string() const;
    void present(std::ostream& out = std::cout) const;

    private:

    struct ClipVertex {
        glm::vec4 clip{0.0f};
        glm::vec4 color{1.0f};
        glm::vec2 uv{0.0f};
    };

    struct ScreenVertex {
        glm::vec3 screen{0.0f};
        float inv_w = 1.0f;
        glm::vec4 color{1.0f};
        glm::vec2 uv{0.0f};
    };

    void rasterize_triangle(const ClipVertex& a,
                            const ClipVertex& b,
                            const ClipVertex& c,
                            const CpuTexture* texture);

    char shade_char(glm::vec3 color) const;

    int width = 80;
    int height = 40;
    std::vector<glm::vec3> color_buffer;
    std::vector<float> depth_buffer;

    std::string ramp = " .:-=+*#%@";
    bool color_enabled = false;
    bool ansi_cursor_home = true;
    bool cull_back_faces = false;
};

#endif
