#ifndef LOOM_PRIMITIVE_3D_H
#define LOOM_PRIMITIVE_3D_H

#include <memory>
#include "object_3d.h"

class Mesh;
class Camera3D;

class Primitive3D : public Object3D {
public:
    enum class Type {
        Plane,
        Cube,
        Sphere,
        Cylinder,
        Cone
    };

    explicit Primitive3D(Type type);

    void set_type(Type type);
    Type get_type() const;
    std::shared_ptr<Mesh> get_mesh() const;
    std::string get_class_name() override { return "Primitive3D"; }
    void draw(const Camera3D& camera);

private:
    Type type;

protected:
    std::shared_ptr<Property> primitive_type_property;

private:
    std::shared_ptr<Mesh> mesh;
};

#endif
