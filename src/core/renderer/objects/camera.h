#ifndef LOOM_CAMERA_H
#define LOOM_CAMERA_H

#include <glm/glm.hpp>

class Camera {
    public:

    Camera(float fov, float near, float far): fov(fov), near(near), far(far) { calculate_projection(); };

    void translate(glm::vec3 position);
    void rotate(float degrees, glm::vec3 axis);

    void set_fov(float fov) { this->fov = fov; calculate_projection(); };
    void set_clipping_planes(float near, float far) { this->near = near; this->far = far;  calculate_projection(); };
    void set_3d(bool is_3d);

    glm::mat4 get_view() const { return view; };
    glm::mat4 get_projection() const { return projection; };

    private:

    void calculate_projection();

    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);
    float fov = 45.0f;
    float near = 0.01f;
    float far = 1000.0f;

};

#endif