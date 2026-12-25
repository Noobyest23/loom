#include "ascii_renderer.h"

#include "../../instance/asset/mesh.h"
#include "../../instance/object/object_3d/camera_3d.h"

#include <stb_image.h>
#include <stdexcept>
#include <utility>

AsciiRenderer::AsciiRenderer(int width, int height, std::ostream& out)
    : rasterizer(width, height),
      out(out) {}

AsciiRenderer::AsciiRenderer(const Window&, int width, int height, std::ostream& out)
    : AsciiRenderer(width, height, out) {}

void AsciiRenderer::clear(glm::vec3 clear_color) {
    rasterizer.clear(clear_color);
}

void AsciiRenderer::resize(glm::ivec2 size) {
    rasterizer.resize(size.x, size.y);
}

unsigned int AsciiRenderer::upload_shader(const char*, const char*) {
    return next_shader_id++;
}

void AsciiRenderer::bind_shader(unsigned int shader) {
    active_shader = shader;
}

void AsciiRenderer::free_shader(unsigned int shader) {
    if (active_shader == shader) {
        active_shader = 0;
    }
}

unsigned int AsciiRenderer::upload_image(const char* path, bool flip_vertically,
                                         int& width, int& height, int& channels) {
    stbi_set_flip_vertically_on_load(flip_vertically ? 1 : 0);
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, 0);
    if (!pixels) {
        throw std::runtime_error(std::string("Failed to load image: ") +
                                 (stbi_failure_reason() ? stbi_failure_reason() : "unknown error"));
    }

    const std::size_t byte_count =
        static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height) *
        static_cast<std::size_t>(channels);
    std::vector<unsigned char> copy(pixels, pixels + byte_count);
    stbi_image_free(pixels);

    return register_texture(width, height, channels, std::move(copy));
}

unsigned int AsciiRenderer::register_texture(int width, int height, int channels,
                                             std::vector<unsigned char> pixels) {
    const unsigned int id = next_texture_id++;
    textures.emplace(id, CpuTexture{width, height, channels, std::move(pixels)});
    return id;
}

void AsciiRenderer::bind_image(unsigned int texture, unsigned int unit) {
    bound_textures.insert_or_assign(unit, texture);
}

void AsciiRenderer::unbind_image(unsigned int unit) {
    bound_textures.erase(unit);
}

void AsciiRenderer::free_image(unsigned int texture) {
    textures.erase(texture);
    for (auto it = bound_textures.begin(); it != bound_textures.end();) {
        if (it->second == texture) {
            it = bound_textures.erase(it);
        } else {
            ++it;
        }
    }
}

void AsciiRenderer::upload_mesh(Mesh& mesh) {
    if (mesh.vao == 0) {
        mesh.vao = next_mesh_id++;
    }
}

void AsciiRenderer::draw_mesh(Mesh& mesh, const Camera3D& camera, const glm::mat4& transform) {
    draw_mesh(mesh, camera.get_view(), camera.get_projection(), transform);
}

void AsciiRenderer::draw_mesh(Mesh& mesh, const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform) {
    if (mesh.vertices.empty() || mesh.indices.empty()) {
        return;
    }

    const CpuTexture* texture = nullptr;
    if (mesh.material) {
        set_material_uniform(*mesh.material, "view", Uniform(view));
        set_material_uniform(*mesh.material, "projection", Uniform(projection));
        set_material_uniform(*mesh.material, "model", Uniform(transform));
        bind_material(*mesh.material);

        const auto& mat_textures = mesh.material->get_textures();
        if (!mat_textures.empty()) {
            const auto it = textures.find(mat_textures.begin()->second.texture);
            if (it != textures.end()) {
                texture = &it->second;
            }
        }
    } else if (const auto bound = bound_textures.find(0); bound != bound_textures.end()) {
        const auto it = textures.find(bound->second);
        if (it != textures.end()) {
            texture = &it->second;
        }
    }

    rasterizer.draw_indexed(mesh.vertices, mesh.indices, view, projection, transform, texture);
}

void AsciiRenderer::free_mesh(Mesh& mesh) {
    mesh.vao = 0;
    mesh.vbo = 0;
    mesh.ebo = 0;
}

void AsciiRenderer::reflect_material(Material&) {}

void AsciiRenderer::set_material_uniform(Material& material, const std::string& name, const Uniform& value) {
    material.uniforms.insert_or_assign(name, value);
}

void AsciiRenderer::bind_material(Material& material) {
    unsigned int unit = 0;
    for (const auto& [name, binding] : material.textures) {
        (void)name;
        bind_image(binding.texture, unit++);
    }
}

void AsciiRenderer::present() const {
    rasterizer.present(out);
}
