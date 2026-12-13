#include <material.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <type_traits>

namespace {
void readUniform(GLuint program, GLint location, Uniform& value) {
    std::visit([&](auto& v) {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, GLint>) {
            glGetUniformiv(program, location, &v);
        } else if constexpr (std::is_same_v<T, GLuint>) {
            glGetUniformuiv(program, location, &v);
        } else if constexpr (std::is_same_v<T, GLfloat>) {
            glGetUniformfv(program, location, &v);
        } else if constexpr (std::is_same_v<T, glm::ivec2> ||
                             std::is_same_v<T, glm::ivec3> ||
                             std::is_same_v<T, glm::ivec4>) {
            glGetUniformiv(program, location, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::uvec2> ||
                             std::is_same_v<T, glm::uvec3> ||
                             std::is_same_v<T, glm::uvec4>) {
            glGetUniformuiv(program, location, glm::value_ptr(v));
        } else {
            glGetUniformfv(program, location, glm::value_ptr(v));
        }
    }, value);
}
}

void Material::reflect_uniforms() {
    GLint count = 0;
    GLuint program = shader.id();
    glGetProgramiv(shader.id(), GL_ACTIVE_UNIFORMS, &count);

    for (GLint i = 0; i < count; i++) {
        char name[256];
        GLsizei nameLength = 0;
        GLint arraySize = 0;
        GLenum type = 0;

        glGetActiveUniform(shader.id(), i, sizeof(name), &nameLength, &arraySize, &type, name);

        const std::string uniformName(name, nameLength);
        GLint location = glGetUniformLocation(shader.id(), name);
        if (location < 0) continue;

        
        switch (type) {
        case GL_INT:
        case GL_BOOL:
        case GL_SAMPLER_1D:
        case GL_SAMPLER_2D:
        case GL_SAMPLER_3D:
        case GL_SAMPLER_CUBE:
        case GL_SAMPLER_1D_SHADOW:
        case GL_SAMPLER_2D_SHADOW: {
            GLint value;
            glGetUniformiv(program, location, &value);
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_UNSIGNED_INT: {
            GLuint value;
            glGetUniformuiv(program, location, &value);
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_FLOAT: {
            GLfloat value;
            glGetUniformfv(program, location, &value);
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_INT_VEC2: {
            glm::ivec2 value;
            glGetUniformiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_INT_VEC3: {
            glm::ivec3 value;
            glGetUniformiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_INT_VEC4: {
            glm::ivec4 value;
            glGetUniformiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_UNSIGNED_INT_VEC2: {
            glm::uvec2 value;
            glGetUniformuiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_UNSIGNED_INT_VEC3: {
            glm::uvec3 value;
            glGetUniformuiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_UNSIGNED_INT_VEC4: {
            glm::uvec4 value;
            glGetUniformuiv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_FLOAT_VEC2: {
            glm::vec2 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_VEC3: {
            glm::vec3 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_VEC4: {
            glm::vec4 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_FLOAT_MAT2: {
            glm::mat2 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT3: {
            glm::mat3 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT4: {
            glm::mat4 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }

        case GL_FLOAT_MAT2x3: {
            glm::mat2x3 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT2x4: {
            glm::mat2x4 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT3x2: {
            glm::mat3x2 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT3x4: {
            glm::mat3x4 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT4x2: {
            glm::mat4x2 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }
        case GL_FLOAT_MAT4x3: {
            glm::mat4x3 value;
            glGetUniformfv(program, location, glm::value_ptr(value));
            uniforms.emplace(uniformName, value);
            break;
        }

        default:
            // Unsupported uniform type, such as a double or an unhandled sampler.
            break;
        }
    }
}

void Material::set(const std::string& name, const Uniform& value) {
    const GLint location = glGetUniformLocation(shader.id(), name.c_str());
    if (location < 0)
        return; // Not found, or optimized out.

    shader.bind();

    std::visit([location](const auto& v) {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, GLint>) {
            glUniform1i(location, v);
        } else if constexpr (std::is_same_v<T, GLuint>) {
            glUniform1ui(location, v);
        } else if constexpr (std::is_same_v<T, GLfloat>) {
            glUniform1f(location, v);
        } else if constexpr (std::is_same_v<T, glm::ivec2>) {
            glUniform2iv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::ivec3>) {
            glUniform3iv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::ivec4>) {
            glUniform4iv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::uvec2>) {
            glUniform2uiv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::uvec3>) {
            glUniform3uiv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::uvec4>) {
            glUniform4uiv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::vec2>) {
            glUniform2fv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::vec3>) {
            glUniform3fv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::vec4>) {
            glUniform4fv(location, 1, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat2>) {
            glUniformMatrix2fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat3>) {
            glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat4>) {
            glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat2x3>) {
            glUniformMatrix2x3fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat2x4>) {
            glUniformMatrix2x4fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat3x2>) {
            glUniformMatrix3x2fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat3x4>) {
            glUniformMatrix3x4fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat4x2>) {
            glUniformMatrix4x2fv(location, 1, GL_FALSE, glm::value_ptr(v));
        } else if constexpr (std::is_same_v<T, glm::mat4x3>) {
            glUniformMatrix4x3fv(location, 1, GL_FALSE, glm::value_ptr(v));
        }
    }, value);

    uniforms.insert_or_assign(name, value);
};

void Material::setTexture(const std::string& name, GLuint texture, GLenum target) {
    textures.insert_or_assign(name, TextureBinding{texture, target});
}

void Material::bind() {
    shader.bind();

    GLint maxTextureUnits = 0;
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
    if (textures.size() > static_cast<std::size_t>(maxTextureUnits))
        throw std::length_error("Material has more textures than available texture units");

    GLuint unit = 0;
    for (const auto& [name, texture] : textures) {
        const GLint location = glGetUniformLocation(shader.id(), name.c_str());
        if (location < 0)
            throw std::out_of_range("Texture sampler not found: " + name);

        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(texture.target, texture.texture);
        glUniform1i(location, static_cast<GLint>(unit));
        ++unit;
    }
}

Uniform Material::get(const std::string& name) const {
    const GLint location = glGetUniformLocation(shader.id(), name.c_str());
    if (location < 0)
        throw std::out_of_range("Uniform not found: " + name);

    const auto it = uniforms.find(name);
    if (it == uniforms.end())
        throw std::out_of_range("Uniform type is unknown: " + name);

    Uniform value = it->second;
    readUniform(shader.id(), location, value);
    return value;
}
