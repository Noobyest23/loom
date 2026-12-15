#ifndef NOVA_SCENE_H
#define NOVA_SCENE_H

#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>

class Object;
class Camera3D;
class Primitive3D;
class Image;
class Shader;
class Material;
class Instance;
class Asset;

class Scene {
    public:
    
    Scene();
    Scene(std::string filepath);

    void ready();
    void update();
    void draw();

    private:

    std::shared_ptr<Object> root;
    std::shared_ptr<Camera3D> camera;
    std::shared_ptr<Primitive3D> primitive;
    std::unordered_map<std::string, std::shared_ptr<Instance>> assets;
    std::chrono::steady_clock::time_point last_update;
};

#endif