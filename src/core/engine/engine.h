#ifndef LOOM_ENGINE_H
#define LOOM_ENGINE_H

#include <memory>

class Window;
class Renderer;
class Scene;
class SilkRuntime;

enum GraphicsBackend {
    OPEN_GL,
    VULKAN
};

class Engine {
    public:

    Engine();
    void run();

    static Engine* get_instance();

    std::shared_ptr<Window> window = nullptr;
    std::shared_ptr<Renderer> renderer = nullptr;
    std::shared_ptr<Scene> scene = nullptr;
    std::shared_ptr<SilkRuntime> script_runtime = nullptr;

    private:

    

    static Engine* instance;
};

#endif