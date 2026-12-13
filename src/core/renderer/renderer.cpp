#include "renderer.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "../window/window.h"
#include <iostream>

Renderer::Renderer(const Window& window) {
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return;
    }
    resize(window.get_size());
}

void Renderer::clear(glm::vec3 clear_color) {
    glClearColor(clear_color.r, clear_color.g, clear_color.b, 1.0f);
}

void Renderer::resize(glm::ivec2 size) {
    glViewport(0, 0, size.x, size.y);
}