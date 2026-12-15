#include "object_2d.h"
#include <glm/gtc/matrix_transform.hpp>

Object2D::Object2D()
    : position_property(std::make_shared<Property>(position)),
      rotation_property(std::make_shared<Property>(rotation)),
      scale_property(std::make_shared<Property>(scale_factor)) {
    properties.emplace("position", position_property);
    properties.emplace("rotation", rotation_property);
    properties.emplace("scale", scale_property);
}

void Object2D::translate(glm::vec2 offset) {
    position += offset;
    *position_property = position;
}

void Object2D::rotate(float degrees) {
    rotation += degrees;
    *rotation_property = rotation;
}

void Object2D::scale(glm::vec2 factor) {
    scale_factor *= factor;
    *scale_property = scale_factor;
}

glm::vec2 Object2D::get_position() const { return position; }
float Object2D::get_rotation() const { return rotation; }
glm::vec2 Object2D::get_scale() const { return scale_factor; }

void Object2D::on_set_property(std::string property_id, std::shared_ptr<Property> property) {
    Object::on_set_property(property_id, std::move(property));
    const auto stored = get_stored_property(property_id);
    if (!stored) {
        return;
    }
    if (property_id == "position") {
        position_property = stored;
        position = std::get<glm::vec2>(*stored);
    } else if (property_id == "rotation") {
        rotation_property = stored;
        rotation = std::get<float>(*stored);
    } else if (property_id == "scale") {
        scale_property = stored;
        scale_factor = std::get<glm::vec2>(*stored);
    }
}

glm::mat4 Object2D::get_transform() const {
    glm::mat4 transform(1.0f);
    transform = glm::translate(transform, glm::vec3(position, 0.0f));
    transform = glm::rotate(transform, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));
    transform = glm::scale(transform, glm::vec3(scale_factor, 1.0f));
    return transform;
}
