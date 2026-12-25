#ifndef LOOM_WINDOW_H
#define LOOM_WINDOW_H

#include "../input/input_event.h"

#include <functional>
#include <glm/glm.hpp>
#include <string>

struct GLFWwindow;

// @export Core/Window
/*
    <p><code>Window</code> wraps a <code>GLFWwindow*</code> and manages window creation, framebuffer resize forwarding, OpenGL buffer swapping, fullscreen toggling, and input callbacks.</p>
*/

// @export Core/Window#Window::set_input_callback()
/*
    <b>Signature:</b>
    <code>void Window::set_input_callback(InputCallback callback)</code>

    <p>Registers a callback (<code>std::function&lt;void(const InputEvent&amp;)&gt;</code>) invoked when GLFW delivers keyboard, character, mouse button, cursor motion, or scroll events during <code>Window::poll()</code>.</p>
*/

// @export Core/Window#Silk Window Global
/*
    <p>In Silk scripts, the global <code>Window</code> userdata object exposes the active engine window.</p>

    <ul>
        <li><code>Window.set_size(width, height)</code> / <code>Window.set_size(vec2)</code> &rarr; <code>Bool</code></li>
        <li><code>Window.get_size()</code> &rarr; <code>vec2</code></li>
        <li><code>Window.get_width()</code> / <code>Window.width()</code> &rarr; <code>Int</code></li>
        <li><code>Window.get_height()</code> / <code>Window.height()</code> &rarr; <code>Int</code></li>
        <li><code>Window.set_fullscreen(enabled)</code> &rarr; <code>Bool</code></li>
        <li><code>Window.toggle_fullscreen()</code> &rarr; <code>Bool</code></li>
        <li><code>Window.is_fullscreen()</code> &rarr; <code>Bool</code></li>
        <li><code>Window.set_title(title)</code> &rarr; <code>Bool</code></li>
    </ul>

    <pre><code class="language-javascript">func on_ready() {
    Window.set_title("My Loom App")
}</code></pre>
*/
class Window {
    public:

    using InputCallback = std::function<void(const InputEvent&)>;

    Window(int width, int height, const char* title);
    Window(glm::vec2 size, const char* title);
    ~Window();

    void poll();
    void paint();
    void set_input_callback(InputCallback callback);

    GLFWwindow* get_handle() { return window; };
    bool should_close();
    const glm::ivec2 get_size() const { return size; };

    void set_size(int width, int height);
    void set_size(glm::ivec2 new_size);
    void set_fullscreen(bool enabled);
    bool toggle_fullscreen();
    bool is_fullscreen() const { return fullscreen; }
    void set_title(const std::string& new_title);
    const std::string& get_title() const { return title; }

    private:

    void create_window();
    void handle_framebuffer_resize(int width, int height);
    void dispatch_input_event(const InputEvent& event);
    void handle_key(int key, int scancode, int action, int mods);
    void handle_char(unsigned int codepoint);
    void handle_mouse_button(int button, int action, int mods);
    void handle_cursor_pos(double xpos, double ypos);
    void handle_scroll(double xoffset, double yoffset);
    glm::vec2 current_cursor_pos();

    glm::ivec2 size;
    glm::ivec2 windowed_size;
    glm::ivec2 windowed_pos{100, 100};
    bool fullscreen = false;
    std::string title;
    InputCallback input_callback;
    glm::vec2 last_cursor_pos{0.0f, 0.0f};
    bool has_cursor_pos = false;

    static bool is_glfw_initialized;
    static int window_count;
    static void initialize_glfw();

    GLFWwindow* window = nullptr;
};

#endif