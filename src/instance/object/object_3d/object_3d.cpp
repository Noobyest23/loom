#include "object_3d.h"
#include <glm/gtc/matrix_transform.hpp>

Object3D::Object3D()
    : position_property(std::make_shared<Property>(position)),
      rotation_property(std::make_shared<Property>(rotation)),
      scale_property(std::make_shared<Property>(scale_factor)) {
    properties.emplace("position", position_property);
    properties.emplace("rotation", rotation_property);
    properties.emplace("scale", scale_property);
}

void Object3D::translate(glm::vec3 offset) {
    position += offset;
    *position_property = position;
}

void Object3D::rotate(float degrees, glm::vec3 axis) {
    rotation += axis * degrees;
    *rotation_property = rotation;
}

void Object3D::scale(glm::vec3 factor) {
    scale_factor *= factor;
    *scale_property = scale_factor;
}

glm::vec3 Object3D::get_position() const { return position; }
glm::vec3 Object3D::get_rotation() const { return rotation; }
glm::vec3 Object3D::get_scale() const { return scale_factor; }

void Object3D::on_set_property(std::string property_id, std::shared_ptr<Property> property) {
    Object::on_set_property(property_id, std::move(property));
    const auto stored = get_stored_property(property_id);
    if (!stored) {
        return;
    }
    if (property_id == "position") {
        position_property = stored;
        position = std::get<glm::vec3>(*stored);
    } else if (property_id == "rotation") {
        rotation_property = stored;
        rotation = std::get<glm::vec3>(*stored);
    } else if (property_id == "scale") {
        scale_property = stored;
        scale_factor = std::get<glm::vec3>(*stored);
    }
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
