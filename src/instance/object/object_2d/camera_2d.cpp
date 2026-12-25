#include "camera_2d.h"

#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

Camera2D::Camera2D()
    : Camera2D(0.0f, 800.0f, 0.0f, 800.0f) {}

Camera2D::Camera2D(float left, float right, float bottom, float top) {
    set_bounds(left, right, bottom, top);
}

void Camera2D::set_bounds(float new_left, float new_right, float new_bottom, float new_top) {
    if (new_left == new_right || new_bottom == new_top) {
        throw std::invalid_argument("Camera2D orthographic bounds must have non-zero width and height");
    }
    left = new_left;
    right = new_right;
    bottom = new_bottom;
    top = new_top;
    calculate_projection();
}

void Camera2D::set_left(float new_left) {
    set_bounds(new_left, right, bottom, top);
}

void Camera2D::set_right(float new_right) {
    set_bounds(left, new_right, bottom, top);
}

void Camera2D::set_bottom(float new_bottom) {
    set_bounds(left, right, new_bottom, top);
}

void Camera2D::set_top(float new_top) {
    set_bounds(left, right, bottom, new_top);
}

glm::mat4 Camera2D::get_view() const {
    return glm::inverse(get_global_transform());
}

void Camera2D::calculate_projection() {
    projection = glm::ortho(left, right, bottom, top);
}
