#include "camera.h"
#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

void Camera::translate(glm::vec3 position) {
    view = glm::translate(view, position);
}

void Camera::rotate(float degrees, glm::vec3 axis) {
    view = glm::rotate(view, glm::radians(degrees), axis);
}

void Camera::set_3d(bool is_3d) {
    glEnable(GL_DEPTH_TEST);
}

void Camera::calculate_projection() {
    projection = glm::perspective(glm::radians(fov), 800.0f / 800.0f, near, far);
}