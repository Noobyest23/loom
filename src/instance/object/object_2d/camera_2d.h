#ifndef LOOM_CAMERA_2D_H
#define LOOM_CAMERA_2D_H

#include <glm/glm.hpp>
#include "object_2d.h"

class Camera2D : public Object2D {
    public:

    Camera2D();
    Camera2D(float left, float right, float bottom, float top);

    std::string get_class_name() override { return "Camera2D"; }

    void set_bounds(float left, float right, float bottom, float top);
    void set_left(float left);
    void set_right(float right);
    void set_bottom(float bottom);
    void set_top(float top);

    float get_left() const { return left; }
    float get_right() const { return right; }
    float get_bottom() const { return bottom; }
    float get_top() const { return top; }

    glm::mat4 get_view() const;
    glm::mat4 get_projection() const { return projection; }

    private:

    void calculate_projection();

    glm::mat4 projection{1.0f};
    float left = 0.0f;
    float right = 800.0f;
    float bottom = 0.0f;
    float top = 800.0f;
};

#endif
