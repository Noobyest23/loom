#ifndef LOOM_WINDOW_H
#define LOOM_WINDOW_H

#include <glm/glm.hpp>
#include <string>

class GLFWwindow;

class Window {
    public:

    Window(int width, int height, const char* title);
    Window(glm::vec2 size, const char* title);
    ~Window();

    void poll();
    void paint();

    GLFWwindow* get_handle() { return window; };
    bool should_window_close();
    const glm::ivec2 get_size() const { return size; };

    private:

    void create_window();

    glm::ivec2 size;
    std::string title;

    static bool is_glfw_initialized;
    static int window_count;
    static void initialize_glfw();

    GLFWwindow* window = nullptr;
};

#endif