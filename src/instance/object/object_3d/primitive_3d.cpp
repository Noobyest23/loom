#include "primitive_3d.h"
#include "../../asset/mesh.h"
#include "camera_3d.h"
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace {
std::shared_ptr<Mesh> create_plane() {
    std::vector<Vertex> vertices = {
        {{-0.5f, 0.0f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},
        {{ 0.5f, 0.0f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f, 0.0f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f, 0.0f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
    };
    return std::make_shared<Mesh>(vertices, std::vector<unsigned int>{0, 1, 2, 0, 2, 3});
}

std::shared_ptr<Mesh> create_cube() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    const glm::vec3 faces[][4] = {
        {{-0.5f,-0.5f, 0.5f},{ 0.5f,-0.5f, 0.5f},{ 0.5f, 0.5f, 0.5f},{-0.5f, 0.5f, 0.5f}},
        {{ 0.5f,-0.5f,-0.5f},{-0.5f,-0.5f,-0.5f},{-0.5f, 0.5f,-0.5f},{ 0.5f, 0.5f,-0.5f}},
        {{-0.5f, 0.5f, 0.5f},{ 0.5f, 0.5f, 0.5f},{ 0.5f, 0.5f,-0.5f},{-0.5f, 0.5f,-0.5f}},
        {{-0.5f,-0.5f,-0.5f},{ 0.5f,-0.5f,-0.5f},{ 0.5f,-0.5f, 0.5f},{-0.5f,-0.5f, 0.5f}},
        {{ 0.5f,-0.5f, 0.5f},{ 0.5f,-0.5f,-0.5f},{ 0.5f, 0.5f,-0.5f},{ 0.5f, 0.5f, 0.5f}},
        {{-0.5f,-0.5f,-0.5f},{-0.5f,-0.5f, 0.5f},{-0.5f, 0.5f, 0.5f},{-0.5f, 0.5f,-0.5f}}
    };
    const glm::vec2 uv[] = {{0,0},{1,0},{1,1},{0,1}};

    for (const auto& face : faces) {
        unsigned int base = vertices.size();
        for (int i = 0; i < 4; ++i) {
            vertices.push_back({face[i], glm::vec3(1.0f), uv[i]});
        }
        indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    return std::make_shared<Mesh>(vertices, indices);
}

std::shared_ptr<Mesh> create_sphere(int latitude_segments = 16, int longitude_segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for (int lat = 0; lat <= latitude_segments; ++lat) {
        float theta = glm::pi<float>() * lat / latitude_segments;
        for (int lon = 0; lon <= longitude_segments; ++lon) {
            float phi = glm::two_pi<float>() * lon / longitude_segments;
            glm::vec3 position{
                0.5f * std::sin(theta) * std::cos(phi),
                0.5f * std::cos(theta),
                0.5f * std::sin(theta) * std::sin(phi)
            };
            vertices.push_back({position, glm::vec3(1.0f),
                {float(lon) / longitude_segments, float(lat) / latitude_segments}});
        }
    }

    for (int lat = 0; lat < latitude_segments; ++lat) {
        for (int lon = 0; lon < longitude_segments; ++lon) {
            unsigned int a = lat * (longitude_segments + 1) + lon;
            unsigned int b = (lat + 1) * (longitude_segments + 1) + lon;
            indices.insert(indices.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    }
    return std::make_shared<Mesh>(vertices, indices);
}

std::shared_ptr<Mesh> create_cylinder(int segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    const float radius = 0.5f;
    const float height = 1.0f;

    vertices.push_back({{0.0f, height / 2.0f, 0.0f}, {1.0f,1.0f,1.0f}, {0.5f,0.5f}});
    vertices.push_back({{0.0f,-height / 2.0f, 0.0f}, {1.0f,1.0f,1.0f}, {0.5f,0.5f}});

    for (int i = 0; i <= segments; ++i) {
        float angle = glm::two_pi<float>() * i / segments;
        float x = radius * std::cos(angle);
        float z = radius * std::sin(angle);
        vertices.push_back({{x, height / 2.0f, z}, {1.0f,1.0f,1.0f}, {float(i)/segments,1.0f}});
        vertices.push_back({{x,-height / 2.0f, z}, {1.0f,1.0f,1.0f}, {float(i)/segments,0.0f}});
    }

    for (int i = 0; i < segments; ++i) {
        unsigned int top_offset = 2 + i * 2;
        unsigned int bottom_offset = top_offset + 1;
        indices.insert(indices.end(), {
            0, top_offset, top_offset + 2,
            1, bottom_offset + 2, bottom_offset,
            top_offset, bottom_offset, top_offset + 2,
            bottom_offset, bottom_offset + 2, top_offset + 2
        });
    }
    return std::make_shared<Mesh>(vertices, indices);
}

std::shared_ptr<Mesh> create_cone(int segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    vertices.push_back({{0.0f, 0.5f, 0.0f}, {1.0f,1.0f,1.0f}, {0.5f,1.0f}});
    vertices.push_back({{0.0f,-0.5f, 0.0f}, {1.0f,1.0f,1.0f}, {0.5f,0.0f}});

    for (int i = 0; i <= segments; ++i) {
        float angle = glm::two_pi<float>() * i / segments;
        vertices.push_back({{0.5f * std::cos(angle), -0.5f,
                             0.5f * std::sin(angle)}, {1.0f,1.0f,1.0f},
                            {float(i)/segments,0.0f}});
    }

    for (int i = 0; i < segments; ++i) {
        unsigned int rim = 2 + i;
        indices.insert(indices.end(), {0, rim, rim + 1, 1, rim + 1, rim});
    }
    return std::make_shared<Mesh>(vertices, indices);
}

std::shared_ptr<Mesh> create_primitive(Primitive3D::Type type) {
    switch (type) {
    case Primitive3D::Type::Plane: return create_plane();
    case Primitive3D::Type::Cube: return create_cube();
    case Primitive3D::Type::Sphere: return create_sphere();
    case Primitive3D::Type::Cylinder: return create_cylinder();
    case Primitive3D::Type::Cone: return create_cone();
    }
    return create_cube();
}
}

Primitive3D::Primitive3D(Type type)
    : type(type),
      primitive_type_property(std::make_shared<Property>(static_cast<int>(type))) {
    properties.emplace("primitive_type", primitive_type_property);

    mesh = create_primitive(type);
}

void Primitive3D::set_type(Type new_type) {
    type = new_type;
    *primitive_type_property = static_cast<int>(type);
    mesh = create_primitive(type);
}

Primitive3D::Type Primitive3D::get_type() const { return type; }
std::shared_ptr<Mesh> Primitive3D::get_mesh() const { return mesh; }

void Primitive3D::draw(const Camera3D& camera) {
    if (mesh) {
        mesh->draw(camera, get_transform());
    }
}
