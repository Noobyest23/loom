#include "opengl_renderer.h"
#include "../../instance/asset/mesh.h"
#include "../../instance/object/object_3d/camera_3d.h"
#include <glm/gtc/type_ptr.hpp>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <variant>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "../window/window.h"
#include <iostream>
#include <cstring>

OpenGLRenderer::OpenGLRenderer(const Window& window) {
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return;
    }
    glEnable(GL_DEPTH_TEST);
    resize(window.get_size());
}

void OpenGLRenderer::clear(glm::vec3 clear_color) {
    glClearColor(clear_color.r, clear_color.g, clear_color.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGLRenderer::resize(glm::ivec2 size) {
    glViewport(0, 0, size.x, size.y);
}

unsigned int OpenGLRenderer::upload_shader(const char* vertexSource, const char* fragmentSource) {
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);
    compile_shader_errors(vertexShader, "VERTEX");

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
    compile_shader_errors(fragmentShader, "FRAGMENT");

    // Link the two shaders together
    unsigned int id = glCreateProgram();
    glAttachShader(id, vertexShader);
    glAttachShader(id, fragmentShader);
    glLinkProgram(id);
    compile_shader_errors(id, "PROGRAM");

    // Delete the shaders because they are in the program now
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return id;
}

void OpenGLRenderer::bind_shader(unsigned int id) {
    glUseProgram(id);
}

void OpenGLRenderer::free_shader(unsigned int id) {
    glDeleteProgram(id);
}

void OpenGLRenderer::compile_shader_errors(unsigned int shader, const char* type) {
    GLint hasCompiled = GL_FALSE;
    GLint logLength = 0;
    char infoLog[1024] = {};
    if (std::strcmp(type, "PROGRAM") != 0) {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &hasCompiled);
        if (hasCompiled == GL_FALSE) {
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
            glGetShaderInfoLog(shader, sizeof(infoLog), NULL, infoLog);
            std::cout << "SHADER_COMPILATION ERROR for: " << type << "\n"
                      << std::string(infoLog, logLength) << std::endl;
        }
    }
    else {
        glGetProgramiv(shader, GL_LINK_STATUS, &hasCompiled);
        if (hasCompiled == GL_FALSE) {
            glGetProgramiv(shader, GL_INFO_LOG_LENGTH, &logLength);
            glGetProgramInfoLog(shader, sizeof(infoLog), NULL, infoLog);
            std::cout << "SHADER_LINKING_ERROR for: " << type << "\n"
                      << std::string(infoLog, logLength) << std::endl;
        }
    }
}

unsigned int OpenGLRenderer::upload_image(const char* path, bool flip_vertically,
                                          int& width, int& height, int& channels) {
    stbi_set_flip_vertically_on_load(flip_vertically ? 1 : 0);
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, 0);
    if (!pixels) {
        throw std::runtime_error(std::string("Failed to load image: ") +
                                 (stbi_failure_reason() ? stbi_failure_reason() : "unknown error"));
    }

    GLenum format = 0;
    GLint internal_format = 0;
    switch (channels) {
    case 1: format = GL_RED; internal_format = GL_R8; break;
    case 2: format = GL_RG; internal_format = GL_RG8; break;
    case 3: format = GL_RGB; internal_format = GL_RGB8; break;
    case 4: format = GL_RGBA; internal_format = GL_RGBA8; break;
    default:
        stbi_image_free(pixels);
        throw std::runtime_error("Unsupported image channel count");
    }

    unsigned int texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLint previous_alignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0,
                 format, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, previous_alignment);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);
    return texture;
}

void OpenGLRenderer::bind_image(unsigned int texture, unsigned int unit) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void OpenGLRenderer::unbind_image(unsigned int unit) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OpenGLRenderer::free_image(unsigned int texture) {
    if (texture != 0) {
        glDeleteTextures(1, &texture);
    }
}

void OpenGLRenderer::upload_mesh(Mesh& mesh) {
    if (mesh.vao != 0) glDeleteVertexArrays(1, &mesh.vao);
    if (mesh.vbo != 0) glDeleteBuffers(1, &mesh.vbo);
    if (mesh.ebo != 0) glDeleteBuffers(1, &mesh.ebo);

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ebo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex),
                 mesh.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(uint32_t),
                 mesh.indices.data(), GL_STATIC_DRAW);

    const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void*>(offsetof(Vertex, color)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void OpenGLRenderer::draw_mesh(Mesh& mesh, const Camera3D& camera, const glm::mat4& transform) {
    draw_mesh(mesh, camera.get_view(), camera.get_projection(), transform);
}

void OpenGLRenderer::draw_mesh(Mesh& mesh, const glm::mat4& view, const glm::mat4& projection, const glm::mat4& transform) {
    if (mesh.vao == 0) return;
    glBindVertexArray(mesh.vao);
    if (mesh.material) {
        set_material_uniform(*mesh.material, "view", Uniform(view));
        set_material_uniform(*mesh.material, "projection", Uniform(projection));
        set_material_uniform(*mesh.material, "model", Uniform(transform));
        bind_material(*mesh.material);
    }
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()),
                   GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void OpenGLRenderer::free_mesh(Mesh& mesh) {
    if (mesh.vao != 0) glDeleteVertexArrays(1, &mesh.vao);
    if (mesh.vbo != 0) glDeleteBuffers(1, &mesh.vbo);
    if (mesh.ebo != 0) glDeleteBuffers(1, &mesh.ebo);
    mesh.vao = mesh.vbo = mesh.ebo = 0;
}

void OpenGLRenderer::reflect_material(Material& material) {
    if (!material.shader || material.shader->id() == 0) return;

    GLint count = 0;
    GLuint program = material.shader->id();
    glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);

    material.uniforms.clear();
    for (GLint i = 0; i < count; ++i) {
        char name[256];
        GLsizei name_length = 0;
        GLint array_size = 0;
        GLenum type = 0;
        glGetActiveUniform(program, i, sizeof(name), &name_length, &array_size, &type, name);

        const std::string uniform_name(name, name_length);
        const GLint location = glGetUniformLocation(program, name);
        if (location < 0) continue;

        switch (type) {
        case GL_FLOAT: { GLfloat v = 0; glGetUniformfv(program, location, &v); material.uniforms.emplace(uniform_name, v); break; }
        case GL_INT:
        case GL_BOOL:
        case GL_SAMPLER_1D:
        case GL_SAMPLER_2D:
        case GL_SAMPLER_3D:
        case GL_SAMPLER_CUBE: { GLint v = 0; glGetUniformiv(program, location, &v); material.uniforms.emplace(uniform_name, v); break; }
        case GL_UNSIGNED_INT: { GLuint v = 0; glGetUniformuiv(program, location, &v); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_VEC2: { glm::vec2 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_VEC3: { glm::vec3 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_VEC4: { glm::vec4 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_INT_VEC2: { glm::ivec2 v{}; glGetUniformiv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_INT_VEC3: { glm::ivec3 v{}; glGetUniformiv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_INT_VEC4: { glm::ivec4 v{}; glGetUniformiv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_MAT2: { glm::mat2 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_MAT3: { glm::mat3 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        case GL_FLOAT_MAT4: { glm::mat4 v{}; glGetUniformfv(program, location, glm::value_ptr(v)); material.uniforms.emplace(uniform_name, v); break; }
        default: break;
        }
    }
}

void OpenGLRenderer::set_material_uniform(Material& material, const std::string& name, const Uniform& value) {
    if (!material.shader || material.shader->id() == 0) return;

    const GLuint program = material.shader->id();
    const GLint location = glGetUniformLocation(program, name.c_str());
    if (location < 0) return;

    glUseProgram(program);
    std::visit([location](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int>) glUniform1i(location, v);
        else if constexpr (std::is_same_v<T, unsigned int>) glUniform1ui(location, v);
        else if constexpr (std::is_same_v<T, float>) glUniform1f(location, v);
        else if constexpr (std::is_same_v<T, glm::ivec2>) glUniform2iv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::ivec3>) glUniform3iv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::ivec4>) glUniform4iv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::uvec2>) glUniform2uiv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::uvec3>) glUniform3uiv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::uvec4>) glUniform4uiv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::vec2>) glUniform2fv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::vec3>) glUniform3fv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::vec4>) glUniform4fv(location, 1, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::mat2>) glUniformMatrix2fv(location, 1, GL_FALSE, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::mat3>) glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(v));
        else if constexpr (std::is_same_v<T, glm::mat4>) glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(v));
    }, value);

    material.uniforms.insert_or_assign(name, value);
}

void OpenGLRenderer::bind_material(Material& material) {
    if (!material.shader || material.shader->id() == 0) return;

    material.shader->bind();

    unsigned int unit = 0;
    for (const auto& [name, texture] : material.textures) {
        const GLint location = glGetUniformLocation(material.shader->id(), name.c_str());
        if (location < 0) throw std::out_of_range("Texture sampler not found: " + name);

        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(texture.target == 0 ? GL_TEXTURE_2D : texture.target, texture.texture);
        glUniform1i(location, static_cast<GLint>(unit));
        ++unit;
    }
}
