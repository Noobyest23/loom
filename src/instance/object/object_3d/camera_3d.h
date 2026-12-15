#ifndef LOOM_CAMERA_3D_H
#define LOOM_CAMERA_3D_H

#include <glm/glm.hpp>
#include "object_3d.h"

class Camera3D : public Object3D {
    public:

    Camera3D();
    Camera3D(float fov, float near, float far);

    void translate(glm::vec3 offset) override;
    void rotate(float degrees, glm::vec3 axis) override;

    void set_fov(float fov) { this->fov = fov; if (fov_property) *fov_property = fov; calculate_projection(); }
    void set_clipping_planes(float near, float far) { this->near = near; this->far = far; if (near_property) *near_property = near; if (far_property) *far_property = far; calculate_projection(); };

    glm::mat4 get_view() const { return view; };
    glm::mat4 get_projection() const { return projection; };

    protected:

    void on_set_property(std::string property_id, std::shared_ptr<Property> property) override;

    std::shared_ptr<Property> fov_property;
    std::shared_ptr<Property> near_property;
    std::shared_ptr<Property> far_property;

    private:

    void calculate_projection();

    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);
    float fov = 45.0f;
    float near = 0.01f;
    float far = 1000.0f;

};

#endif