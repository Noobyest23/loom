#ifndef LOOM_CAMERA_2D_H
#define LOOM_CAMERA_2D_H

#include <glm/glm.hpp>
#include "object_2d.h"

class Camera2D : public Object2D {
public:
    Camera2D();
    Camera2D(float left, float right, float bottom, float top);

    void translate(glm::vec2 offset) override;

    glm::mat4 get_view() const { return view; }
    glm::mat4 get_projection() const { return projection; }

protected:
    void on_set_property(std::string property_id, std::shared_ptr<Property> property) override;

    std::shared_ptr<Property> left_property;
    std::shared_ptr<Property> right_property;
    std::shared_ptr<Property> bottom_property;
    std::shared_ptr<Property> top_property;

private:
    void calculate_projection();

    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);
    float left = 0.0f;
    float right = 800.0f;
    float bottom = 0.0f;
    float top = 800.0f;
};

#endif
