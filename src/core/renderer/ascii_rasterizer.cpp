#include "ascii_rasterizer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
float edge_function(const glm::vec2& a, const glm::vec2& b, const glm::vec2& p) {
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
}

int to_byte(float v) {
    return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
}
} // namespace

glm::vec4 CpuTexture::sample(glm::vec2 uv) const {
    if (width <= 0 || height <= 0 || channels <= 0 || pixels.empty()) {
        return glm::vec4(1.0f);
    }

    // Repeat wrap into [0, 1).
    const float u = uv.x - std::floor(uv.x);
    const float v = uv.y - std::floor(uv.y);

    const int x = std::clamp(static_cast<int>(u * static_cast<float>(width)), 0, width - 1);
    const int y = std::clamp(static_cast<int>(v * static_cast<float>(height)), 0, height - 1);
    const std::size_t idx = (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                             static_cast<std::size_t>(x)) * static_cast<std::size_t>(channels);

    const float inv = 1.0f / 255.0f;
    switch (channels) {
    case 1: {
        const float r = static_cast<float>(pixels[idx]) * inv;
        return glm::vec4(r, r, r, 1.0f);
    }
    case 2: {
        const float r = static_cast<float>(pixels[idx]) * inv;
        const float a = static_cast<float>(pixels[idx + 1]) * inv;
        return glm::vec4(r, r, r, a);
    }
    case 3:
        return glm::vec4(
            static_cast<float>(pixels[idx]) * inv,
            static_cast<float>(pixels[idx + 1]) * inv,
            static_cast<float>(pixels[idx + 2]) * inv,
            1.0f);
    default:
        return glm::vec4(
            static_cast<float>(pixels[idx]) * inv,
            static_cast<float>(pixels[idx + 1]) * inv,
            static_cast<float>(pixels[idx + 2]) * inv,
            static_cast<float>(pixels[idx + 3]) * inv);
    }
}

AsciiRasterizer::AsciiRasterizer(int width, int height) {
    resize(width, height);
    clear();
}

void AsciiRasterizer::resize(int new_width, int new_height) {
    if (new_width <= 0 || new_height <= 0) {
        throw std::invalid_argument("AsciiRasterizer dimensions must be positive");
    }
    width = new_width;
    height = new_height;
    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    color_buffer.assign(count, glm::vec3(0.0f));
    depth_buffer.assign(count, 1.0f);
}

void AsciiRasterizer::clear(glm::vec3 clear_color) {
    std::fill(color_buffer.begin(), color_buffer.end(), clear_color);
    std::fill(depth_buffer.begin(), depth_buffer.end(), 1.0f);
}

void AsciiRasterizer::draw_indexed(const std::vector<Vertex>& vertices,
                                   const std::vector<uint32_t>& indices,
                                   const glm::mat4& view,
                                   const glm::mat4& projection,
                                   const glm::mat4& model,
                                   const CpuTexture* texture) {
    if (vertices.empty() || indices.size() < 3) {
        return;
    }

    const glm::mat4 mvp = projection * view * model;

    std::vector<ClipVertex> transformed;
    transformed.reserve(vertices.size());
    for (const auto& v : vertices) {
        transformed.push_back(ClipVertex{
            mvp * glm::vec4(v.position, 1.0f),
            v.color,
            v.uv
        });
    }

    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        const uint32_t i0 = indices[i];
        const uint32_t i1 = indices[i + 1];
        const uint32_t i2 = indices[i + 2];
        if (i0 >= transformed.size() || i1 >= transformed.size() || i2 >= transformed.size()) {
            continue;
        }
        rasterize_triangle(transformed[i0], transformed[i1], transformed[i2], texture);
    }
}

void AsciiRasterizer::rasterize_triangle(const ClipVertex& a,
                                         const ClipVertex& b,
                                         const ClipVertex& c,
                                         const CpuTexture* texture) {
    // Sutherland-Hodgman clip against near plane: z + w >= 0.
    const ClipVertex input[3] = {a, b, c};
    ClipVertex clipped[4];
    int clipped_count = 0;

    auto lerp_vertex = [](const ClipVertex& v0, const ClipVertex& v1, float t) {
        return ClipVertex{
            v0.clip + (v1.clip - v0.clip) * t,
            v0.color + (v1.color - v0.color) * t,
            v0.uv + (v1.uv - v0.uv) * t
        };
    };

    for (int i = 0; i < 3; ++i) {
        const ClipVertex& curr = input[i];
        const ClipVertex& next = input[(i + 1) % 3];
        const float d_curr = curr.clip.z + curr.clip.w;
        const float d_next = next.clip.z + next.clip.w;
        const bool in_curr = d_curr >= 0.0f;
        const bool in_next = d_next >= 0.0f;

        if (in_curr && in_next) {
            if (clipped_count < 4) clipped[clipped_count++] = next;
        } else if (in_curr && !in_next) {
            const float t = d_curr / (d_curr - d_next);
            if (clipped_count < 4) clipped[clipped_count++] = lerp_vertex(curr, next, t);
        } else if (!in_curr && in_next) {
            const float t = d_curr / (d_curr - d_next);
            if (clipped_count < 4) clipped[clipped_count++] = lerp_vertex(curr, next, t);
            if (clipped_count < 4) clipped[clipped_count++] = next;
        }
    }

    if (clipped_count < 3) {
        return;
    }

    auto to_screen = [this](const ClipVertex& v, ScreenVertex& out) -> bool {
        if (v.clip.w <= 1e-6f) {
            return false;
        }
        const float inv_w = 1.0f / v.clip.w;
        const glm::vec3 ndc = glm::vec3(v.clip) * inv_w;
        out.screen.x = (ndc.x * 0.5f + 0.5f) * static_cast<float>(width);
        out.screen.y = (1.0f - (ndc.y * 0.5f + 0.5f)) * static_cast<float>(height);
        out.screen.z = ndc.z * 0.5f + 0.5f;
        out.inv_w = inv_w;
        out.color = v.color;
        out.uv = v.uv;
        return true;
    };

    for (int i = 1; i + 1 < clipped_count; ++i) {
        ScreenVertex v0, v1, v2;
        if (!to_screen(clipped[0], v0) ||
            !to_screen(clipped[i], v1) ||
            !to_screen(clipped[i + 1], v2)) {
            continue;
        }

        const glm::vec2 p0(v0.screen.x, v0.screen.y);
        const glm::vec2 p1(v1.screen.x, v1.screen.y);
        const glm::vec2 p2(v2.screen.x, v2.screen.y);

        const float area = edge_function(p0, p1, p2);
        if (std::fabs(area) < 1e-6f) {
            continue;
        }
        if (cull_back_faces && area > 0.0f) {
            // Note: screen Y is flipped, so positive area corresponds to CW in NDC.
            continue;
        }

        const int min_x = std::max(0, static_cast<int>(std::floor(std::min({p0.x, p1.x, p2.x}))));
        const int max_x = std::min(width - 1, static_cast<int>(std::ceil(std::max({p0.x, p1.x, p2.x}))));
        const int min_y = std::max(0, static_cast<int>(std::floor(std::min({p0.y, p1.y, p2.y}))));
        const int max_y = std::min(height - 1, static_cast<int>(std::ceil(std::max({p0.y, p1.y, p2.y}))));

        const float inv_area = 1.0f / area;

        for (int y = min_y; y <= max_y; ++y) {
            for (int x = min_x; x <= max_x; ++x) {
                const glm::vec2 p(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f);
                const float b0 = edge_function(p1, p2, p) * inv_area;
                const float b1 = edge_function(p2, p0, p) * inv_area;
                const float b2 = edge_function(p0, p1, p) * inv_area;

                if (b0 < 0.0f || b1 < 0.0f || b2 < 0.0f) {
                    continue;
                }

                const float depth = b0 * v0.screen.z + b1 * v1.screen.z + b2 * v2.screen.z;
                if (depth < 0.0f || depth > 1.0f) {
                    continue;
                }

                const std::size_t idx = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                                        static_cast<std::size_t>(x);
                if (depth >= depth_buffer[idx]) {
                    continue;
                }

                const float interp_inv_w = b0 * v0.inv_w + b1 * v1.inv_w + b2 * v2.inv_w;
                if (interp_inv_w <= 1e-6f) {
                    continue;
                }

                glm::vec4 color = (b0 * v0.color * v0.inv_w +
                                   b1 * v1.color * v1.inv_w +
                                   b2 * v2.color * v2.inv_w) / interp_inv_w;

                if (texture) {
                    const glm::vec2 uv = (b0 * v0.uv * v0.inv_w +
                                          b1 * v1.uv * v1.inv_w +
                                          b2 * v2.uv * v2.inv_w) / interp_inv_w;
                    color *= texture->sample(uv);
                }

                if (color.a < 0.05f) {
                    continue;
                }

                const glm::vec3 src(color.r, color.g, color.b);
                if (color.a < 0.999f) {
                    color_buffer[idx] = src * color.a + color_buffer[idx] * (1.0f - color.a);
                } else {
                    color_buffer[idx] = src;
                }
                depth_buffer[idx] = depth;
            }
        }
    }
}

void AsciiRasterizer::set_ramp(std::string new_ramp) {
    if (new_ramp.empty()) {
        throw std::invalid_argument("ASCII character ramp must not be empty");
    }
    ramp = std::move(new_ramp);
}

glm::vec3 AsciiRasterizer::get_pixel(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return glm::vec3(0.0f);
    }
    return color_buffer[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                        static_cast<std::size_t>(x)];
}

float AsciiRasterizer::get_depth(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return 1.0f;
    }
    return depth_buffer[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                        static_cast<std::size_t>(x)];
}

char AsciiRasterizer::shade_char(glm::vec3 color) const {
    const float luminance = std::clamp(
        0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b,
        0.0f, 1.0f);
    const std::size_t index = static_cast<std::size_t>(
        std::lround(luminance * static_cast<float>(ramp.size() - 1)));
    return ramp[index];
}

std::string AsciiRasterizer::to_string() const {
    std::string out;
    out.reserve(static_cast<std::size_t>(height) *
                (static_cast<std::size_t>(width) * (color_enabled ? 20u : 1u) + 1u) + 16u);

    for (int y = 0; y < height; ++y) {
        const std::size_t row = static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
        for (int x = 0; x < width; ++x) {
            const glm::vec3 color = color_buffer[row + static_cast<std::size_t>(x)];
            const char ch = shade_char(color);
            if (color_enabled) {
                out += "\x1b[38;2;";
                out += std::to_string(to_byte(color.r));
                out += ';';
                out += std::to_string(to_byte(color.g));
                out += ';';
                out += std::to_string(to_byte(color.b));
                out += 'm';
            }
            out.push_back(ch);
        }
        if (y + 1 < height) {
            out.push_back('\n');
        }
    }

    if (color_enabled) {
        out += "\x1b[0m";
    }
    return out;
}

void AsciiRasterizer::present(std::ostream& out) const {
    if (ansi_cursor_home) {
        out << "\x1b[H";
    }
    out << to_string() << '\n';
    out.flush();
}
