#include "object_3d.h"

#include <glm/gtc/matrix_transform.hpp>

void Object3D::translate(glm::vec3 offset) {
    position += offset;
}

void Object3D::rotate(float degrees, glm::vec3 axis) {
    rotation += axis * degrees;
}

void Object3D::scale(glm::vec3 factor) {
    scale_factor *= factor;
}

void Object3D::set_position(glm::vec3 new_position) {
    position = new_position;
}

void Object3D::set_rotation(glm::vec3 degrees) {
    rotation = degrees;
}

void Object3D::set_scale(glm::vec3 new_scale) {
    scale_factor = new_scale;
}

glm::vec3 Object3D::get_position() const {
    return position;
}

glm::vec3 Object3D::get_rotation() const {
    return rotation;
}

glm::vec3 Object3D::get_scale() const {
    return scale_factor;
}

glm::mat4 Object3D::get_transform() const {
    glm::mat4 transform(1.0f);
    transform = glm::translate(transform, position);
    transform = glm::rotate(transform, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    transform = glm::rotate(transform, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    transform = glm::rotate(transform, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    transform = glm::scale(transform, scale_factor);
    return transform;
}

glm::mat4 Object3D::get_global_transform() const {
    for (auto ancestor = get_parent().lock(); ancestor; ancestor = ancestor->get_parent().lock()) {
        if (auto parent_3d = std::dynamic_pointer_cast<Object3D>(ancestor)) {
            return parent_3d->get_global_transform() * get_transform();
        }
    }
    return get_transform();
}
