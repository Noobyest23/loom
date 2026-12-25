#include "camera_3d.h"

#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

Camera3D::Camera3D()
    : Camera3D(45.0f, 0.01f, 1000.0f, 1.0f) {}

Camera3D::Camera3D(float new_fov, float new_near, float new_far, float new_aspect) {
    if (new_fov <= 0.0f || new_fov >= 180.0f) {
        throw std::invalid_argument("Camera3D FOV must be between 0 and 180 degrees");
    }
    if (new_near <= 0.0f || new_far <= new_near) {
        throw std::invalid_argument("Camera3D clipping planes must satisfy 0 < near < far");
    }
    if (new_aspect <= 0.0f) {
        throw std::invalid_argument("Camera3D aspect ratio must be positive");
    }
    fov = new_fov;
    near_plane = new_near;
    far_plane = new_far;
    aspect_ratio = new_aspect;
    calculate_projection();
}

void Camera3D::set_fov(float new_fov) {
    if (new_fov <= 0.0f || new_fov >= 180.0f) {
        throw std::invalid_argument("Camera3D FOV must be between 0 and 180 degrees");
    }
    fov = new_fov;
    calculate_projection();
}

void Camera3D::set_clipping_planes(float new_near, float new_far) {
    if (new_near <= 0.0f || new_far <= new_near) {
        throw std::invalid_argument("Camera3D clipping planes must satisfy 0 < near < far");
    }
    near_plane = new_near;
    far_plane = new_far;
    calculate_projection();
}

void Camera3D::set_aspect_ratio(float new_aspect) {
    if (new_aspect <= 0.0f) {
        throw std::invalid_argument("Camera3D aspect ratio must be positive");
    }
    aspect_ratio = new_aspect;
    calculate_projection();
}

glm::mat4 Camera3D::get_view() const {
    return glm::inverse(get_global_transform());
}

void Camera3D::calculate_projection() {
    projection = glm::perspective(glm::radians(fov), aspect_ratio, near_plane, far_plane);
}
