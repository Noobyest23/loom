#ifndef LOOM_MATERIAL_H
#define LOOM_MATERIAL_H

#include <glm/glm.hpp>
#include "shader.h"

#include <string>
#include <unordered_map>
#include <variant>
#include "asset.h"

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
    explicit Material(Shader shader);

    void set(const std::string& name, const Uniform& value);
    void setTexture(const std::string& name, unsigned int texture, unsigned int target = 0);
    void bind();

    Uniform get(const std::string& name) const;

private:
    friend class Renderer;

    struct TextureBinding {
        unsigned int texture;
        unsigned int target;
    };

    UniformMap uniforms;
    std::unordered_map<std::string, TextureBinding> textures;
    Shader shader;
};

#endif
