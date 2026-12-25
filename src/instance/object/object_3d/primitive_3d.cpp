#include "primitive_3d.h"

#include "../../asset/mesh.h"
#include "camera_3d.h"

#include <cmath>
#include <cstdint>
#include <glm/gtc/constants.hpp>
#include <vector>

namespace {
std::shared_ptr<Mesh> create_plane() {
    std::vector<Vertex> vertices = {
        {glm::vec4(1.0f), {-0.5f, 0.0f, -0.5f}, {0.0f, 0.0f}},
        {glm::vec4(1.0f), { 0.5f, 0.0f, -0.5f}, {1.0f, 0.0f}},
        {glm::vec4(1.0f), { 0.5f, 0.0f,  0.5f}, {1.0f, 1.0f}},
        {glm::vec4(1.0f), {-0.5f, 0.0f,  0.5f}, {0.0f, 1.0f}}
    };
    return std::make_shared<Mesh>(std::move(vertices), std::vector<uint32_t>{0, 1, 2, 0, 2, 3});
}

std::shared_ptr<Mesh> create_cube() {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    vertices.reserve(24);
    indices.reserve(36);

    const glm::vec3 faces[][4] = {
        {{-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}},
        {{ 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}},
        {{-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}},
        {{-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f}},
        {{ 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f}},
        {{-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f}}
    };
    const glm::vec2 uv[] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};

    for (const auto& face : faces) {
        const uint32_t base = static_cast<uint32_t>(vertices.size());
        for (int i = 0; i < 4; ++i) {
            vertices.push_back({glm::vec4(1.0f), face[i], uv[i]});
        }
        indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
}

std::shared_ptr<Mesh> create_sphere(int latitude_segments = 16, int longitude_segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    for (int lat = 0; lat <= latitude_segments; ++lat) {
        const float theta = glm::pi<float>() * static_cast<float>(lat) / static_cast<float>(latitude_segments);
        for (int lon = 0; lon <= longitude_segments; ++lon) {
            const float phi = glm::two_pi<float>() * static_cast<float>(lon) / static_cast<float>(longitude_segments);
            const glm::vec3 position{
                0.5f * std::sin(theta) * std::cos(phi),
                0.5f * std::cos(theta),
                0.5f * std::sin(theta) * std::sin(phi)
            };
            const glm::vec2 uv{
                static_cast<float>(lon) / static_cast<float>(longitude_segments),
                static_cast<float>(lat) / static_cast<float>(latitude_segments)
            };
            vertices.push_back({glm::vec4(1.0f), position, uv});
        }
    }

    for (int lat = 0; lat < latitude_segments; ++lat) {
        for (int lon = 0; lon < longitude_segments; ++lon) {
            const uint32_t a = static_cast<uint32_t>(lat * (longitude_segments + 1) + lon);
            const uint32_t b = static_cast<uint32_t>((lat + 1) * (longitude_segments + 1) + lon);
            indices.insert(indices.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    }
    return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
}

std::shared_ptr<Mesh> create_cylinder(int segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    const float radius = 0.5f;
    const float height = 1.0f;

    vertices.push_back({glm::vec4(1.0f), {0.0f,  height / 2.0f, 0.0f}, {0.5f, 0.5f}});
    vertices.push_back({glm::vec4(1.0f), {0.0f, -height / 2.0f, 0.0f}, {0.5f, 0.5f}});

    for (int i = 0; i <= segments; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(segments);
        const float angle = glm::two_pi<float>() * u;
        const float x = radius * std::cos(angle);
        const float z = radius * std::sin(angle);
        vertices.push_back({glm::vec4(1.0f), {x,  height / 2.0f, z}, {u, 1.0f}});
        vertices.push_back({glm::vec4(1.0f), {x, -height / 2.0f, z}, {u, 0.0f}});
    }

    for (int i = 0; i < segments; ++i) {
        const uint32_t top_offset = static_cast<uint32_t>(2 + i * 2);
        const uint32_t bottom_offset = top_offset + 1;
        indices.insert(indices.end(), {
            0, top_offset, top_offset + 2,
            1, bottom_offset + 2, bottom_offset,
            top_offset, bottom_offset, top_offset + 2,
            bottom_offset, bottom_offset + 2, top_offset + 2
        });
    }
    return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
}

std::shared_ptr<Mesh> create_cone(int segments = 32) {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    vertices.push_back({glm::vec4(1.0f), {0.0f,  0.5f, 0.0f}, {0.5f, 1.0f}});
    vertices.push_back({glm::vec4(1.0f), {0.0f, -0.5f, 0.0f}, {0.5f, 0.0f}});

    for (int i = 0; i <= segments; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(segments);
        const float angle = glm::two_pi<float>() * u;
        vertices.push_back({
            glm::vec4(1.0f),
            {0.5f * std::cos(angle), -0.5f, 0.5f * std::sin(angle)},
            {u, 0.0f}
        });
    }

    for (int i = 0; i < segments; ++i) {
        const uint32_t rim = static_cast<uint32_t>(2 + i);
        indices.insert(indices.end(), {0, rim, rim + 1, 1, rim + 1, rim});
    }
    return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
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
} // namespace

Primitive3D::Primitive3D(Type type)
    : type(type),
      mesh(create_primitive(type)) {}

void Primitive3D::set_type(Type new_type) {
    type = new_type;
    std::shared_ptr<Material> existing_material;
    if (mesh) {
        existing_material = mesh->get_material();
    }
    mesh = create_primitive(type);
    if (mesh && existing_material) {
        mesh->attach_material(std::move(existing_material));
    }
}

void Primitive3D::draw(const Camera3D& camera) const {
    if (mesh) {
        mesh->draw(camera, get_global_transform());
    }
}
