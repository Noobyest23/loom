#ifndef LOOM_OBJECT_3D_H
#define LOOM_OBJECT_3D_H

#include <glm/glm.hpp>
#include "../object.h"

class Object3D : public Object {
    public:

    Object3D() = default;

    std::string get_class_name() override { return "Object3D"; }

    virtual void translate(glm::vec3 offset);
    virtual void rotate(float degrees, glm::vec3 axis);
    virtual void scale(glm::vec3 factor);

    virtual void set_position(glm::vec3 position);
    virtual void set_rotation(glm::vec3 degrees);
    virtual void set_scale(glm::vec3 scale);

    glm::vec3 get_position() const;
    glm::vec3 get_rotation() const;
    glm::vec3 get_scale() const;

    glm::mat4 get_transform() const;
    glm::mat4 get_global_transform() const;

    private:

    glm::vec3 position{0.0f, 0.0f, 0.0f};
    glm::vec3 rotation{0.0f, 0.0f, 0.0f};
    glm::vec3 scale_factor{1.0f, 1.0f, 1.0f};
};

#endif
