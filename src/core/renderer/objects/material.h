#ifndef LOOM_MATERIAL_H
#define LOOM_MATERIAL_H

#include <glm/glm.hpp>
#include "shader.h"

#include <string>
#include <unordered_map>
#include <variant>

using Uniform = std::variant<
    GLint, GLuint, GLfloat,
    glm::ivec2, glm::ivec3, glm::ivec4,
    glm::uvec2, glm::uvec3, glm::uvec4,
    glm::vec2,  glm::vec3,  glm::vec4,
    glm::mat2, glm::mat3, glm::mat4,
    glm::mat2x3, glm::mat2x4,
    glm::mat3x2, glm::mat3x4,
    glm::mat4x2, glm::mat4x3
>;

using UniformMap = std::unordered_map<std::string, Uniform>;

class Material {
public:
    explicit Material(Shader shader) : shader(shader) {
        reflect_uniforms();
    }

    void set(const std::string& name, const Uniform& value);
    void setTexture(const std::string& name, GLuint texture, GLenum target = GL_TEXTURE_2D);
    void bind();

    Uniform get(const std::string& name) const;

private:
    struct TextureBinding {
        GLuint texture;
        GLenum target;
    };

    void reflect_uniforms();
    UniformMap uniforms;
    std::unordered_map<std::string, TextureBinding> textures;
    Shader shader;
};

#endif
