#ifndef LOOM_IMAGE_H
#define LOOM_IMAGE_H

#include "asset.h"

#include <cstdint>
#include <string>

class Image : public Asset {
    public:

    Image() = default;
    explicit Image(const std::string& path, bool flip_vertically = true);
    ~Image() override;

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    std::string get_class_name() override { return "Image"; }

    void upload();
    void bind(unsigned int unit = 0) const;
    void unbind(unsigned int unit = 0) const;
    void free();

    uint32_t id() const { return texture_id; }
    int width() const { return image_width; }
    int height() const { return image_height; }
    int channels() const { return channel_count; }

    bool get_flip_vertically() const { return flip_vertically; }
    void set_flip_vertically(bool flip) { flip_vertically = flip; }

    protected:

    json on_save() override;
    void on_load(json& data) override;

    private:

    friend class OpenGLRenderer;

    uint32_t texture_id = 0;
    int image_width = 0;
    int image_height = 0;
    int channel_count = 0;
    bool flip_vertically = true;
};

#endif
