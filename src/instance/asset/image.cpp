#include "image.h"
#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

#include <string>
#include <utility>

Image::Image(const char* path, bool flipVertically)
    : flip_vertically_property(std::make_shared<Property>(flipVertically)) {
    set("filepath", std::make_shared<Property>(std::string(path ? path : "")));
    properties.emplace("flip_vertically", flip_vertically_property);

    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        textureId = Engine::get_instance()->renderer->upload_image(
            path, flipVertically, imageWidth, imageHeight, channelCount);
    }
}

Image::~Image() {
    free();
}

Image::Image(Image&& other) noexcept
    : flip_vertically_property(std::move(other.flip_vertically_property)),
      textureId(std::exchange(other.textureId, 0)),
      imageWidth(std::exchange(other.imageWidth, 0)),
      imageHeight(std::exchange(other.imageHeight, 0)),
      channelCount(std::exchange(other.channelCount, 0)) {
    properties.emplace("flip_vertically", flip_vertically_property);
}

Image& Image::operator=(Image&& other) noexcept {
    if (this != &other) {
        free();
        flip_vertically_property = std::move(other.flip_vertically_property);
        properties.emplace("flip_vertically", flip_vertically_property);
        textureId = std::exchange(other.textureId, 0);
        imageWidth = std::exchange(other.imageWidth, 0);
        imageHeight = std::exchange(other.imageHeight, 0);
        channelCount = std::exchange(other.channelCount, 0);
    }
    return *this;
}

void Image::bind(unsigned int unit) const {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->bind_image(textureId, unit);
    }
}

void Image::unbind(unsigned int unit) const {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->unbind_image(unit);
    }
}

void Image::free() {
    if (textureId != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->free_image(textureId);
        textureId = 0;
    }
}
