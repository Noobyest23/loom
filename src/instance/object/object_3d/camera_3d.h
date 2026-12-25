#ifndef LOOM_CAMERA_3D_H
#define LOOM_CAMERA_3D_H

#include <glm/glm.hpp>
#include "object_3d.h"

class Camera3D : public Object3D {
    public:

    Camera3D();
    Camera3D(float fov, float near_plane, float far_plane, float aspect_ratio = 1.0f);

    std::string get_class_name() override { return "Camera3D"; }

    void set_fov(float fov);
    void set_clipping_planes(float near_plane, float far_plane);
    void set_aspect_ratio(float aspect_ratio);

    float get_fov() const { return fov; }
    float get_near() const { return near_plane; }
    float get_far() const { return far_plane; }
    float get_aspect_ratio() const { return aspect_ratio; }

    glm::mat4 get_view() const;
    glm::mat4 get_projection() const { return projection; }

    private:

    void calculate_projection();

    glm::mat4 projection{1.0f};
    float fov = 45.0f;
    float near_plane = 0.01f;
    float far_plane = 1000.0f;
    float aspect_ratio = 1.0f;
};

#endif
