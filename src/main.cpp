#include <iostream>
#include <string_view>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "silk.h"
#include "core/engine/engine.h"

int width = 800;
int height = 800;

// @export #Loom
/*
    <p><strong>Loom</strong> is a C++20 2D/3D engine powered by OpenGL/GLFW and embedded <strong>Silk</strong> scripting.</p>

    <b>Architecture Overview:</b>
    <ul>
        <li><a href="#config" data-page="config"><code>.loom/config.ini</code></a>: Startup configuration for window dimensions, title, scene file, and render backend.</li>
        <li><a href="#core-engine" data-page="core-engine"><code>Engine</code></a>: Owns the <a href="#core-window" data-page="core-window"><code>Window</code></a>, <a href="#core-renderer" data-page="core-renderer"><code>Renderer</code></a>, <a href="#core-scene" data-page="core-scene"><code>Scene</code></a>, and <a href="#core-silkscripting" data-page="core-silkscripting"><code>SilkRuntime</code></a>.</li>
        <li><a href="#instance" data-page="instance"><code>Instance</code></a>: Base class for properties, JSON save/load, and attached Silk scripts, branching into <a href="#instance-object" data-page="instance-object"><code>Object</code></a> and <a href="#instance-asset" data-page="instance-asset"><code>Asset</code></a> hierarchies.</li>
        <li><a href="#core-inputevent" data-page="core-inputevent"><code>InputEvent</code></a>: Window keyboard, text, mouse button, cursor motion, and scroll events routed through the scene tree.</li>
    </ul>

    <b>Main Loop Order:</b>
    <pre><code class="language-text">scene->ready()
while (!window->should_close()):
    window->poll()
    for event in pending_input_events:
        scene->input_event(event)
    renderer->clear(...)
    scene->update()
    scene->draw()
    window->paint()</code></pre>
*/

int main(int argc, char* argv[]) {
    bool terminal_mode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--t") {
            terminal_mode = true;
        }
    }

    if (!terminal_mode) {
        std::cout << "Hello world!\n";
    }

    Engine engine(terminal_mode);
    engine.run();

    return 0;
}
