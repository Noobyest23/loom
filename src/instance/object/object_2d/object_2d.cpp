#include "object_2d.h"

#include <glm/gtc/matrix_transform.hpp>

void Object2D::translate(glm::vec2 offset) {
    position += offset;
}

void Object2D::rotate(float degrees) {
    rotation += degrees;
}

void Object2D::scale(glm::vec2 factor) {
    scale_factor *= factor;
}

void Object2D::set_position(glm::vec2 new_position) {
    position = new_position;
}

void Object2D::set_rotation(float degrees) {
    rotation = degrees;
}

void Object2D::set_scale(glm::vec2 new_scale) {
    scale_factor = new_scale;
}

glm::vec2 Object2D::get_position() const {
    return position;
}

float Object2D::get_rotation() const {
    return rotation;
}

glm::vec2 Object2D::get_scale() const {
    return scale_factor;
}

glm::mat4 Object2D::get_transform() const {
    glm::mat4 transform(1.0f);
    transform = glm::translate(transform, glm::vec3(position, 0.0f));
    transform = glm::rotate(transform, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));
    transform = glm::scale(transform, glm::vec3(scale_factor, 1.0f));
    return transform;
}

glm::mat4 Object2D::get_global_transform() const {
    for (auto ancestor = get_parent().lock(); ancestor; ancestor = ancestor->get_parent().lock()) {
        if (auto parent_2d = std::dynamic_pointer_cast<Object2D>(ancestor)) {
            return parent_2d->get_global_transform() * get_transform();
        }
    }
    return get_transform();
}
