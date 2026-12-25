#ifndef LOOM_MATERIAL_H
#define LOOM_MATERIAL_H

#include "asset.h"
#include "shader.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>

class Image;

using Uniform = std::variant<
    int, unsigned int, float,
    glm::ivec2, glm::ivec3, glm::ivec4,
    glm::uvec2, glm::uvec3, glm::uvec4,
    glm::vec2,  glm::vec3,  glm::vec4,
    glm::mat2, glm::mat3, glm::mat4,
    glm::mat2x3, glm::mat2x4,
    glm::mat3x2, glm::mat3x4,
    glm::mat4x2, glm::mat4x3
>;

using UniformMap = std::unordered_map<std::string, Uniform>;

class Material : public Asset {
    public:

    struct TextureBinding {
        unsigned int texture = 0;
        unsigned int target = 0;
    };

    Material() = default;
    explicit Material(std::shared_ptr<Shader> shader);
    explicit Material(std::string file);
    ~Material() override = default;

    std::string get_class_name() override { return "Material"; }

    void set_shader(std::shared_ptr<Shader> shader);
    std::shared_ptr<Shader> get_shader() const { return shader; }

    void reflect();
    void set(const std::string& name, const Uniform& value);
    void set_texture(const std::string& name, unsigned int texture, unsigned int target = 0);
    void set_texture(const std::string& name, const Image& image, unsigned int target = 0);
    void bind();

    bool has(const std::string& name) const;
    Uniform get(const std::string& name) const;
    const UniformMap& get_uniforms() const { return uniforms; }
    const std::unordered_map<std::string, TextureBinding>& get_textures() const { return textures; }

    protected:

    json on_save() override;
    void on_load(json& data) override;

    private:

    friend class OpenGLRenderer;
    friend class AsciiRenderer;

    UniformMap uniforms;
    std::unordered_map<std::string, TextureBinding> textures;
    std::shared_ptr<Shader> shader;
};

#endif
