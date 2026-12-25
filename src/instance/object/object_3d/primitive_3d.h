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

    explicit Primitive3D(Type type = Type::Cube);

    std::string get_class_name() override { return "Primitive3D"; }

    void set_type(Type type);
    Type get_type() const { return type; }

    std::shared_ptr<Mesh> get_mesh() const { return mesh; }
    void draw(const Camera3D& camera) const;

    private:

    Type type = Type::Cube;
    std::shared_ptr<Mesh> mesh;
};

#endif
