#include "image.h"

#include "../../core/engine/engine.h"
#include "../../core/renderer/renderer.h"

#include <utility>

Image::Image(const std::string& path, bool flip_vertically)
    : flip_vertically(flip_vertically) {
    filepath = path;
    upload();
}

Image::~Image() {
    free();
}

Image::Image(Image&& other) noexcept
    : Asset(std::move(other)),
      texture_id(std::exchange(other.texture_id, 0)),
      image_width(std::exchange(other.image_width, 0)),
      image_height(std::exchange(other.image_height, 0)),
      channel_count(std::exchange(other.channel_count, 0)),
      flip_vertically(other.flip_vertically) {}

Image& Image::operator=(Image&& other) noexcept {
    if (this != &other) {
        free();
        Asset::operator=(std::move(other));
        texture_id = std::exchange(other.texture_id, 0);
        image_width = std::exchange(other.image_width, 0);
        image_height = std::exchange(other.image_height, 0);
        channel_count = std::exchange(other.channel_count, 0);
        flip_vertically = other.flip_vertically;
    }
    return *this;
}

void Image::upload() {
    if (filepath.empty()) {
        return;
    }

    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        free();
        texture_id = Engine::get_instance()->renderer->upload_image(
            filepath.c_str(), flip_vertically, image_width, image_height, channel_count);
    }
}

void Image::bind(unsigned int unit) const {
    if (texture_id != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->bind_image(texture_id, unit);
    }
}

void Image::unbind(unsigned int unit) const {
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->unbind_image(unit);
    }
}

void Image::free() {
    if (texture_id != 0 && Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->free_image(texture_id);
        texture_id = 0;
    }
}

json Image::on_save() {
    json data = Asset::on_save();
    data["flip_vertically"] = flip_vertically;
    return data;
}

void Image::on_load(json& data) {
    Asset::on_load(data);
    if (data.contains("flip_vertically") && data["flip_vertically"].is_boolean()) {
        flip_vertically = data["flip_vertically"].get<bool>();
    }
    upload();
}
