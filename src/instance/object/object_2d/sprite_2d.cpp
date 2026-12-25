#include "sprite_2d.h"

#include "../../asset/image.h"
#include "../../asset/material.h"
#include "../../asset/mesh.h"
#include "camera_2d.h"

#include <utility>

Sprite2D::Sprite2D() {
    mesh = std::make_shared<Mesh>();
    rebuild_mesh();
}

Sprite2D::Sprite2D(std::shared_ptr<Image> initial_texture)
    : texture(std::move(initial_texture)) {
    if (texture && texture->width() > 0 && texture->height() > 0) {
        size = {
            static_cast<float>(texture->width()),
            static_cast<float>(texture->height())
        };
    }
    mesh = std::make_shared<Mesh>();
    rebuild_mesh();
}

void Sprite2D::set_texture(std::shared_ptr<Image> new_texture) {
    texture = std::move(new_texture);
    sync_texture_binding();
}

void Sprite2D::set_material(std::shared_ptr<Material> material) {
    if (mesh) {
        mesh->attach_material(std::move(material));
        sync_texture_binding();
    }
}

std::shared_ptr<Material> Sprite2D::get_material() const {
    return mesh ? mesh->get_material() : nullptr;
}

void Sprite2D::set_size(glm::vec2 new_size) {
    size = new_size;
    rebuild_mesh();
}

void Sprite2D::set_origin(glm::vec2 new_origin) {
    origin = new_origin;
    rebuild_mesh();
}

void Sprite2D::set_color(glm::vec4 new_color) {
    color = new_color;
    rebuild_mesh();
}

void Sprite2D::set_flip_x(bool flip) {
    flip_x = flip;
    rebuild_mesh();
}

void Sprite2D::set_flip_y(bool flip) {
    flip_y = flip;
    rebuild_mesh();
}

void Sprite2D::set_uv_rect(glm::vec2 min_uv, glm::vec2 max_uv) {
    uv_min = min_uv;
    uv_max = max_uv;
    rebuild_mesh();
}

void Sprite2D::draw(const Camera2D& camera) const {
    if (!mesh) {
        return;
    }
    if (needs_upload) {
        mesh->upload();
        needs_upload = false;
    }
    mesh->draw(camera.get_view(), camera.get_projection(), get_global_transform());
}

void Sprite2D::rebuild_mesh() {
    if (!mesh) {
        mesh = std::make_shared<Mesh>();
    }

    const float min_x = -origin.x * size.x;
    const float max_x = min_x + size.x;
    const float min_y = -origin.y * size.y;
    const float max_y = min_y + size.y;

    const float u0 = flip_x ? uv_max.x : uv_min.x;
    const float u1 = flip_x ? uv_min.x : uv_max.x;
    const float v0 = flip_y ? uv_max.y : uv_min.y;
    const float v1 = flip_y ? uv_min.y : uv_max.y;

    mesh->vertices = {
        {color, {min_x, min_y, 0.0f}, {u0, v0}},
        {color, {max_x, min_y, 0.0f}, {u1, v0}},
        {color, {max_x, max_y, 0.0f}, {u1, v1}},
        {color, {min_x, max_y, 0.0f}, {u0, v1}}
    };
    mesh->indices = {0, 1, 2, 0, 2, 3};
    needs_upload = true;
}

void Sprite2D::sync_texture_binding() {
    if (mesh && mesh->get_material() && texture && texture->id() != 0) {
        mesh->get_material()->set_texture("albedo", *texture, 0);
    }
}
