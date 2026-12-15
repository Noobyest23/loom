#include "engine.h"
#include "../../utils.h"
#include "../window/window.h"
#include "../renderer/renderer.h"
#include "../scene/scene.h"
#include "../scripting/silk_runtime.h"

Engine* Engine::instance = nullptr;

Engine::Engine() {
    IniParser parser;
    parser.load(".loom/config.ini");

    int width = parser.get_int("width");
    int height = parser.get_int("height");
    std::string title = parser.get_string("title");

    std::string scene_file = parser.get_string("scene_file");

    window = std::make_shared<Window>(width, height, title.c_str());
    renderer = std::make_shared<Renderer>(*window);
    script_runtime = SilkRuntime::global();
    Engine::instance = this;
    scene = std::make_shared<Scene>(scene_file);
}

void Engine::run() {
    scene->ready();
    while (!window->should_close()) {
        renderer->clear(glm::vec3(0.07f, 0.13f, 0.17f));

        scene->update();
        scene->draw();

        window->poll();
        window->paint();
    }
}

Engine* Engine::get_instance() {
    return instance;
}