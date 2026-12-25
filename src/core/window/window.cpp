#include "window.h"
#include "../engine/engine.h"
#include "../renderer/renderer.h"
#include <GLFW/glfw3.h>
#include <stdexcept>
#include <utility>

namespace {
InputEvent::Action action_from_glfw(int action) {
    switch (action) {
        case GLFW_PRESS: return InputEvent::Action::Press;
        case GLFW_RELEASE: return InputEvent::Action::Release;
        case GLFW_REPEAT: return InputEvent::Action::Repeat;
        default: return InputEvent::Action::None;
    }
}
} // namespace

bool Window::is_glfw_initialized = false;
int Window::window_count = 0;

void Window::initialize_glfw() {
    if (!is_glfw_initialized) {
        if (glfwInit() != GLFW_TRUE) {
            throw std::runtime_error("Failed to initialize GLFW");
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        is_glfw_initialized = true;
    }
}

Window::Window(int width, int height, const char* title)
    : size(width, height), windowed_size(width, height), title(title) {
    initialize_glfw();
    create_window();
    glfwMakeContextCurrent(window);
    ++window_count;
}

Window::Window(glm::vec2 size, const char* title)
    : size(size), windowed_size(size), title(title) {
    initialize_glfw();
    create_window();
    glfwMakeContextCurrent(window);
    ++window_count;
}

Window::~Window() {
    if (window) {
        glfwDestroyWindow(window);
        --window_count;
    }
    if (window_count == 0) {
        glfwTerminate();
        is_glfw_initialized = false;
    }
}

void Window::poll() {
    glfwPollEvents();
}

void Window::paint() {
    glfwSwapBuffers(window);
}

void Window::set_input_callback(InputCallback callback) {
    input_callback = std::move(callback);
}

void Window::create_window() {
    window = glfwCreateWindow(size.x, size.y, title.c_str(), 0, 0);
    if (!window) {
        throw std::runtime_error("Failed to create GLFW window");
    }
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow* handle, int width, int height) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_framebuffer_resize(width, height);
        }
    });
    glfwSetKeyCallback(window, [](GLFWwindow* handle, int key, int scancode, int action, int mods) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_key(key, scancode, action, mods);
        }
    });
    glfwSetCharCallback(window, [](GLFWwindow* handle, unsigned int codepoint) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_char(codepoint);
        }
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* handle, int button, int action, int mods) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_mouse_button(button, action, mods);
        }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* handle, double xpos, double ypos) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_cursor_pos(xpos, ypos);
        }
    });
    glfwSetScrollCallback(window, [](GLFWwindow* handle, double xoffset, double yoffset) {
        if (auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle))) {
            self->handle_scroll(xoffset, yoffset);
        }
    });
}

void Window::handle_framebuffer_resize(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    size = glm::ivec2(width, height);
    if (Engine::get_instance() && Engine::get_instance()->renderer) {
        Engine::get_instance()->renderer->resize(size);
    }
}

void Window::dispatch_input_event(const InputEvent& event) {
    if (input_callback) {
        input_callback(event);
    }
}

glm::vec2 Window::current_cursor_pos() {
    if (!has_cursor_pos && window) {
        double xpos = 0.0;
        double ypos = 0.0;
        glfwGetCursorPos(window, &xpos, &ypos);
        last_cursor_pos = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
        has_cursor_pos = true;
    }
    return last_cursor_pos;
}

void Window::handle_key(int key, int scancode, int action, int mods) {
    InputEvent event;
    event.type = InputEvent::Type::Key;
    event.action = action_from_glfw(action);
    event.key = key;
    event.scancode = scancode;
    event.mods = mods;
    event.position = current_cursor_pos();
    dispatch_input_event(event);
}

void Window::handle_char(unsigned int codepoint) {
    InputEvent event;
    event.type = InputEvent::Type::Char;
    event.action = InputEvent::Action::Press;
    event.codepoint = codepoint;
    event.position = current_cursor_pos();
    dispatch_input_event(event);
}

void Window::handle_mouse_button(int button, int action, int mods) {
    InputEvent event;
    event.type = InputEvent::Type::MouseButton;
    event.action = action_from_glfw(action);
    event.button = button;
    event.mods = mods;
    event.position = current_cursor_pos();
    dispatch_input_event(event);
}

void Window::handle_cursor_pos(double xpos, double ypos) {
    const glm::vec2 pos(static_cast<float>(xpos), static_cast<float>(ypos));
    InputEvent event;
    event.type = InputEvent::Type::MouseMotion;
    event.position = pos;
    event.delta = has_cursor_pos ? (pos - last_cursor_pos) : glm::vec2(0.0f);
    last_cursor_pos = pos;
    has_cursor_pos = true;
    dispatch_input_event(event);
}

void Window::handle_scroll(double xoffset, double yoffset) {
    InputEvent event;
    event.type = InputEvent::Type::MouseScroll;
    event.scroll = glm::vec2(static_cast<float>(xoffset), static_cast<float>(yoffset));
    event.position = current_cursor_pos();
    dispatch_input_event(event);
}

void Window::set_size(int width, int height) {
    set_size(glm::ivec2(width, height));
}

void Window::set_size(glm::ivec2 new_size) {
    if (new_size.x <= 0 || new_size.y <= 0) {
        throw std::invalid_argument("Window size dimensions must be positive");
    }
    windowed_size = new_size;
    if (!window) {
        size = new_size;
        return;
    }
    if (fullscreen) {
        GLFWmonitor* monitor = glfwGetWindowMonitor(window);
        if (!monitor) {
            monitor = glfwGetPrimaryMonitor();
        }
        if (monitor) {
            glfwSetWindowMonitor(window, monitor, 0, 0, new_size.x, new_size.y, GLFW_DONT_CARE);
        }
    } else {
        glfwSetWindowSize(window, new_size.x, new_size.y);
    }

    int fb_w = 0;
    int fb_h = 0;
    glfwGetFramebufferSize(window, &fb_w, &fb_h);
    if (fb_w > 0 && fb_h > 0) {
        handle_framebuffer_resize(fb_w, fb_h);
    } else {
        handle_framebuffer_resize(new_size.x, new_size.y);
    }
}

void Window::set_fullscreen(bool enabled) {
    if (fullscreen == enabled) {
        return;
    }
    if (!window) {
        fullscreen = enabled;
        return;
    }

    if (enabled) {
        glfwGetWindowPos(window, &windowed_pos.x, &windowed_pos.y);
        glfwGetWindowSize(window, &windowed_size.x, &windowed_size.y);
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        if (!monitor) {
            throw std::runtime_error("No primary monitor available for fullscreen");
        }
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (!mode) {
            throw std::runtime_error("Unable to query primary monitor video mode");
        }
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        fullscreen = true;
    } else {
        glfwSetWindowMonitor(
            window,
            nullptr,
            windowed_pos.x,
            windowed_pos.y,
            windowed_size.x,
            windowed_size.y,
            0);
        fullscreen = false;
    }

    int fb_w = 0;
    int fb_h = 0;
    glfwGetFramebufferSize(window, &fb_w, &fb_h);
    if (fb_w > 0 && fb_h > 0) {
        handle_framebuffer_resize(fb_w, fb_h);
    }
}

bool Window::toggle_fullscreen() {
    set_fullscreen(!fullscreen);
    return fullscreen;
}

void Window::set_title(const std::string& new_title) {
    title = new_title;
    if (window) {
        glfwSetWindowTitle(window, title.c_str());
    }
}

bool Window::should_close() {
    return glfwWindowShouldClose(window);
}