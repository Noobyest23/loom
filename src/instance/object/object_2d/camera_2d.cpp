#include "camera_2d.h"
#include <glm/gtc/matrix_transform.hpp>

namespace {
void register_camera_property(
    std::unordered_map<std::string, std::shared_ptr<Property>>& properties,
    const std::string& name,
    std::shared_ptr<Property>& property,
    Property value) {
    property = std::make_shared<Property>(std::move(value));
    properties.emplace(name, property);
}
}

Camera2D::Camera2D()
    : Camera2D(0.0f, 800.0f, 0.0f, 800.0f) {}

Camera2D::Camera2D(float left, float right, float bottom, float top)
    : left(left), right(right), bottom(bottom), top(top) {
    register_camera_property(properties, "left", left_property, left);
    register_camera_property(properties, "right", right_property, right);
    register_camera_property(properties, "bottom", bottom_property, bottom);
    register_camera_property(properties, "top", top_property, top);
    calculate_projection();
}

void Camera2D::translate(glm::vec2 offset) {
    Object2D::translate(offset);
    view = glm::translate(view, glm::vec3(offset, 0.0f));
}

void Camera2D::on_set_property(std::string property_id, std::shared_ptr<Property> property) {
    Object2D::on_set_property(property_id, std::move(property));
    const auto stored = get_stored_property(property_id);
    if (!stored) {
        return;
    }
    if (property_id == "left") {
        left_property = stored;
        left = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "right") {
        right_property = stored;
        right = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "bottom") {
        bottom_property = stored;
        bottom = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "top") {
        top_property = stored;
        top = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "position" || property_id == "rotation") {
        glm::mat4 next_view(1.0f);
        next_view = glm::translate(next_view, glm::vec3(get_position(), 0.0f));
        next_view = glm::rotate(next_view, glm::radians(get_rotation()), glm::vec3(0.0f, 0.0f, 1.0f));
        view = next_view;
    }
}

void Camera2D::calculate_projection() {
    projection = glm::ortho(left, right, bottom, top);
}
