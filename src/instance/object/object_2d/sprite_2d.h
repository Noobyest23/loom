#ifndef LOOM_SPRITE_2D_H
#define LOOM_SPRITE_2D_H

#include <glm/glm.hpp>
#include <memory>
#include "object_2d.h"

class Image;
class Material;
class Mesh;
class Camera2D;

class Sprite2D : public Object2D {
    public:

    Sprite2D();
    explicit Sprite2D(std::shared_ptr<Image> texture);

    std::string get_class_name() override { return "Sprite2D"; }

    void set_texture(std::shared_ptr<Image> texture);
    std::shared_ptr<Image> get_texture() const { return texture; }

    void set_material(std::shared_ptr<Material> material);
    std::shared_ptr<Material> get_material() const;

    void set_size(glm::vec2 size);
    glm::vec2 get_size() const { return size; }

    void set_origin(glm::vec2 origin);
    glm::vec2 get_origin() const { return origin; }

    void set_color(glm::vec4 color);
    glm::vec4 get_color() const { return color; }

    void set_flip_x(bool flip);
    bool is_flipped_x() const { return flip_x; }

    void set_flip_y(bool flip);
    bool is_flipped_y() const { return flip_y; }

    void set_uv_rect(glm::vec2 min_uv, glm::vec2 max_uv);
    glm::vec2 get_uv_min() const { return uv_min; }
    glm::vec2 get_uv_max() const { return uv_max; }

    std::shared_ptr<Mesh> get_mesh() const { return mesh; }
    void draw(const Camera2D& camera) const;

    private:

    void rebuild_mesh();
    void sync_texture_binding();

    std::shared_ptr<Image> texture;
    std::shared_ptr<Mesh> mesh;

    glm::vec2 size{1.0f, 1.0f};
    glm::vec2 origin{0.5f, 0.5f};
    glm::vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec2 uv_min{0.0f, 0.0f};
    glm::vec2 uv_max{1.0f, 1.0f};
    bool flip_x = false;
    bool flip_y = false;
    mutable bool needs_upload = true;
};

#endif
