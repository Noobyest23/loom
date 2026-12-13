#include "window.h"
#include <GLFW/glfw3.h>
#include <stdexcept>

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
    : size(width, height), title(title) {
    initialize_glfw();
    create_window();
    glfwMakeContextCurrent(window);
    ++window_count;
}

Window::Window(glm::vec2 size, const char* title)
    : size(size), title(title) {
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

void Window::create_window() {
    window = glfwCreateWindow(size.x, size.y, title.c_str(), 0, 0);
    if (!window) {
        throw std::runtime_error("Failed to create GLFW window");
    }
}

bool Window::should_window_close() {
    return glfwWindowShouldClose(window);
}