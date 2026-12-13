#ifndef LOOM_IMAGE_H
#define LOOM_IMAGE_H

#include <glad/glad.h>

class Image {
public:
    explicit Image(const char* path, bool flipVertically = true);
    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    void bind(GLuint unit = 0) const;
    void unbind(GLuint unit = 0) const;
    void free();

    GLuint id() const { return textureId; }
    GLsizei width() const { return imageWidth; }
    GLsizei height() const { return imageHeight; }
    GLint channels() const { return channelCount; }

private:
    GLuint textureId = 0;
    GLsizei imageWidth = 0;
    GLsizei imageHeight = 0;
    GLint channelCount = 0;
};

#endif
