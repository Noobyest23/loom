#ifndef NOVA_SCENE_H
#define NOVA_SCENE_H

#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class Object;
class Camera2D;
class Camera3D;
class Primitive3D;
class Sprite2D;
class Image;
class Shader;
class Material;
class Instance;
class Asset;
struct InputEvent;

// @export Core/Scene
/*
    <p><code>Scene</code> manages the scene graph rooted at an <a href="#instance-object" data-page="instance-object"><code>Object</code></a>, loaded assets (<code>Image</code>, <code>Shader</code>, <code>Material</code>, scripted <code>Asset</code>s), active cameras, and frame timing for updates.</p>
*/

// @export Core/Scene#Scene(filepath)
/*
    <b>Signature:</b>
    <code>Scene::Scene(std::string filepath)</code>

    <p>Loads a JSON scene file containing <code>assets</code> and <code>root</code> objects, instantiates scene assets and object hierarchies, applies properties, transforms, scripts, and materials.</p>
*/

// @export Core/Scene#Lifecycle Methods
/*
    <ul>
        <li><code>void ready()</code>: Invokes <code>root->ready()</code> and initializes the delta timer.</li>
        <li><code>void input_event(const InputEvent&amp; event)</code>: Forwards an input event to <code>root->input(event)</code>.</li>
        <li><code>void update()</code>: Computes elapsed seconds since the previous update and calls <code>root->update(delta)</code>.</li>
        <li><code>void draw()</code>: Draws all <code>Primitive3D</code> objects with the active <code>Camera3D</code> and all <code>Sprite2D</code> objects with the active <code>Camera2D</code>.</li>
        <li><code>std::shared_ptr&lt;Object&gt; get_root() const</code>: Returns the root <code>Object</code> of the scene.</li>
    </ul>
*/
class Scene {
    public:

    Scene();
    explicit Scene(std::string filepath);

    void ready();
    void update();
    void update(float delta);
    void draw();
    void input_event(const InputEvent& event);

    std::shared_ptr<Object> get_root() const { return root; }
    std::shared_ptr<Camera3D> get_camera_3d() const { return camera_3d; }
    std::shared_ptr<Camera2D> get_camera_2d() const { return camera_2d; }
    std::shared_ptr<Instance> get_asset(const std::string& name) const;
    const std::unordered_map<std::string, std::shared_ptr<Instance>>& get_assets() const { return assets; }

    private:

    std::shared_ptr<Object> root;
    std::shared_ptr<Camera3D> camera_3d;
    std::shared_ptr<Camera2D> camera_2d;
    std::vector<std::shared_ptr<Primitive3D>> primitives_3d;
    std::vector<std::shared_ptr<Sprite2D>> sprites_2d;
    std::unordered_map<std::string, std::shared_ptr<Instance>> assets;
    std::chrono::steady_clock::time_point last_update;
};

#endif
