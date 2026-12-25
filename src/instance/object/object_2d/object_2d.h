#ifndef LOOM_OBJECT_2D_H
#define LOOM_OBJECT_2D_H

#include <glm/glm.hpp>
#include "../object.h"

class Object2D : public Object {
    public:

    Object2D() = default;

    std::string get_class_name() override { return "Object2D"; }

    virtual void translate(glm::vec2 offset);
    virtual void rotate(float degrees);
    virtual void scale(glm::vec2 factor);

    virtual void set_position(glm::vec2 position);
    virtual void set_rotation(float degrees);
    virtual void set_scale(glm::vec2 scale);

    glm::vec2 get_position() const;
    float get_rotation() const;
    glm::vec2 get_scale() const;

    glm::mat4 get_transform() const;
    glm::mat4 get_global_transform() const;

    private:

    glm::vec2 position{0.0f, 0.0f};
    float rotation = 0.0f;
    glm::vec2 scale_factor{1.0f, 1.0f};
};

#endif
