#ifndef LOOM_OBJECT_3D_H
#define LOOM_OBJECT_3D_H

#include <glm/glm.hpp>
#include "../object.h"

class Object3D : public Object {
public:
    Object3D();

    virtual void translate(glm::vec3 position);
    virtual void rotate(float degrees, glm::vec3 axis);
    void scale(glm::vec3 factor);

    glm::vec3 get_position() const;
    glm::vec3 get_rotation() const;
    glm::vec3 get_scale() const;
    glm::mat4 get_transform() const;

protected:
    void on_set_property(std::string property_id, std::shared_ptr<Property> property) override;

    std::shared_ptr<Property> position_property;
    std::shared_ptr<Property> rotation_property;
    std::shared_ptr<Property> scale_property;

private:
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f);
    glm::vec3 scale_factor = glm::vec3(1.0f);
};

#endif
