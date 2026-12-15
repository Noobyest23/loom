#ifndef LOOM_OBJECT_2D_H
#define LOOM_OBJECT_2D_H

#include <glm/glm.hpp>
#include "../object.h"

class Object2D : public Object {
public:
    Object2D();

    virtual void translate(glm::vec2 position);
    virtual void rotate(float degrees);
    void scale(glm::vec2 factor);

    glm::vec2 get_position() const;
    float get_rotation() const;
    glm::vec2 get_scale() const;
    glm::mat4 get_transform() const;

protected:
    void on_set_property(std::string property_id, std::shared_ptr<Property> property) override;

    std::shared_ptr<Property> position_property;
    std::shared_ptr<Property> rotation_property;
    std::shared_ptr<Property> scale_property;

private:
    glm::vec2 position = glm::vec2(0.0f);
    float rotation = 0.0f;
    glm::vec2 scale_factor = glm::vec2(1.0f);
};

#endif
