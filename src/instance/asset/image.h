#ifndef LOOM_IMAGE_H
#define LOOM_IMAGE_H

#include "asset.h"

class Image : public Asset {
public:
    explicit Image(const char* path, bool flipVertically = true);
    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    void bind(unsigned int unit = 0) const;
    void unbind(unsigned int unit = 0) const;
    void free();

    unsigned int id() const { return textureId; }
    int width() const { return imageWidth; }
    int height() const { return imageHeight; }
    int channels() const { return channelCount; }

protected:
    std::shared_ptr<Property> flip_vertically_property;

private:
    friend class Renderer;

    unsigned int textureId = 0;
    int imageWidth = 0;
    int imageHeight = 0;
    int channelCount = 0;
};

#endif
