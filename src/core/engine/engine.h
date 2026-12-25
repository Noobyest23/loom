#ifndef LOOM_ENGINE_H
#define LOOM_ENGINE_H

#include "../input/input_event.h"

#include <memory>
#include <vector>

class Window;
class Renderer;
class Scene;
class SilkRuntime;

enum GraphicsBackend {
    OPEN_GL,
    VULKAN
};

// @export Core/Engine
/*
    <p><code>Engine</code> is the top-level runtime coordinator that initializes the window, renderer, Silk scripting runtime, and active scene, then drives the main loop.</p>
*/

// @export Core/Engine#Engine::run()
/*
    <b>Signature:</b>
    <code>void Engine::run()</code>

    <p>Calls <code>scene->ready()</code> once, then loops until <code>window->should_close()</code>. Each frame polls window events, dispatches queued <a href="#core-inputevent" data-page="core-inputevent"><code>InputEvent</code></a>s to <code>scene->input_event(event)</code>, clears the framebuffer, runs <code>scene->update()</code> and <code>scene->draw()</code>, and swaps buffers with <code>window->paint()</code>.</p>
*/

// @export Core/Engine#Engine::get_instance()
/*
    <b>Signature:</b>
    <code>static Engine* Engine::get_instance()</code>

    <p>Returns the active global <code>Engine*</code> pointer created during construction, or <code>nullptr</code> after destruction.</p>
*/
class Engine {
    public:

    explicit Engine(bool terminal_mode = false);
    ~Engine();
    void run();

    static Engine* get_instance();

    bool is_terminal_mode() const { return terminal_mode; }

    std::shared_ptr<Window> window = nullptr;
    std::shared_ptr<Renderer> renderer = nullptr;
    std::shared_ptr<Scene> scene = nullptr;
    std::shared_ptr<SilkRuntime> script_runtime = nullptr;

    private:

    void run_terminal();
    bool read_terminal_input();

    bool terminal_mode = false;
    glm::vec2 terminal_cursor_pos{0.0f, 0.0f};
    std::vector<InputEvent> pending_input_events;

    static Engine* instance;
};

#endif