#include "camera_3d.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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

Camera3D::Camera3D()
    : Camera3D(45.0f, 0.01f, 1000.0f) {}

Camera3D::Camera3D(float fov, float near, float far)
    : fov(fov), near(near), far(far) {
    register_camera_property(properties, "fov", fov_property, fov);
    register_camera_property(properties, "near", near_property, near);
    register_camera_property(properties, "far", far_property, far);
    calculate_projection();
}

void Camera3D::translate(glm::vec3 offset) {
    Object3D::translate(offset);
    view = glm::translate(view, offset);
}

void Camera3D::rotate(float degrees, glm::vec3 axis) {
    Object3D::rotate(degrees, axis);
    view = glm::rotate(view, glm::radians(degrees), axis);
}

void Camera3D::on_set_property(std::string property_id, std::shared_ptr<Property> property) {
    Object3D::on_set_property(property_id, std::move(property));
    const auto stored = get_stored_property(property_id);
    if (!stored) {
        return;
    }
    if (property_id == "fov") {
        fov_property = stored;
        fov = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "near") {
        near_property = stored;
        near = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "far") {
        far_property = stored;
        far = std::get<float>(*stored);
        calculate_projection();
    } else if (property_id == "position" || property_id == "rotation") {
        glm::mat4 next_view(1.0f);
        next_view = glm::translate(next_view, get_position());
        const glm::vec3 rot = get_rotation();
        next_view = glm::rotate(next_view, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
        next_view = glm::rotate(next_view, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
        next_view = glm::rotate(next_view, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
        view = next_view;
    }
}

void Camera3D::calculate_projection() {
    projection = glm::perspective(glm::radians(fov), 800.0f / 800.0f, near, far);
}