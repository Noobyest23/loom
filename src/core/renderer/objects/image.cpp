#include "image.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <stdexcept>
#include <string>
#include <utility>

Image::Image(const char* path, bool flipVertically) {
    stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);

    stbi_uc* pixels = stbi_load(path, &imageWidth, &imageHeight, &channelCount, 0);
    if (!pixels) {
        throw std::runtime_error(
            "Failed to load image '" + std::string(path) + "': " + stbi_failure_reason());
    }

    GLenum format = 0;
    GLint internalFormat = 0;
    switch (channelCount) {
    case 1:
        format = GL_RED;
        internalFormat = GL_R8;
        break;
    case 2:
        format = GL_RG;
        internalFormat = GL_RG8;
        break;
    case 3:
        format = GL_RGB;
        internalFormat = GL_RGB8;
        break;
    case 4:
        format = GL_RGBA;
        internalFormat = GL_RGBA8;
        break;
    default:
        stbi_image_free(pixels);
        throw std::runtime_error("Unsupported image channel count: " +
                                 std::to_string(channelCount));
    }

    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLint previousAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imageWidth, imageHeight, 0,
                 format, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);
}

Image::~Image() {
    free();
}

Image::Image(Image&& other) noexcept
    : textureId(std::exchange(other.textureId, 0)),
      imageWidth(std::exchange(other.imageWidth, 0)),
      imageHeight(std::exchange(other.imageHeight, 0)),
      channelCount(std::exchange(other.channelCount, 0)) {}

Image& Image::operator=(Image&& other) noexcept {
    if (this != &other) {
        free();
        textureId = std::exchange(other.textureId, 0);
        imageWidth = std::exchange(other.imageWidth, 0);
        imageHeight = std::exchange(other.imageHeight, 0);
        channelCount = std::exchange(other.channelCount, 0);
    }
    return *this;
}

void Image::bind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, textureId);
}

void Image::unbind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Image::free() {
    if (textureId != 0) {
        glDeleteTextures(1, &textureId);
        textureId = 0;
    }
}
