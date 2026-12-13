#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "silk.h"
#include "core/renderer/objects/shader.h"
#include "core/renderer/objects/material.h"
#include "core/renderer/objects/mesh.h"
#include "core/renderer/objects/image.h"
#include "core/renderer/objects/camera.h"
#include "core/window/window.h"
#include "core/renderer/renderer.h"

int width = 800;
int height = 800;

int main() {
	std::cout << "Hello world!\n";
    // 3D Positions
    std::vector<GLfloat> vertices = {
        -0.5f, 0.0f, -0.5f,   0.8f, 0.3f, 0.02f,   0.0f, 0.0f,
         0.5f, 0.0f, -0.5f,   0.8f, 0.3f, 0.02f,   5.0f, 0.0f,
         0.5f, 0.0f,  0.5f,   1.0f, 0.6f, 0.32f,   0.0f, 0.0f,
        -0.5f, 0.0f,  0.5f,   0.9f, 0.45f, 0.17f,  5.0f, 0.0f,
         0.0f, 0.8f,  0.0f,   0.9f, 0.45f, 0.17f,  2.5f, 5.0f
    };

    std::vector<GLuint> indices = {
        0, 1, 2,  // base
        0, 2, 3,
        3, 2, 4,  // sides
        2, 1, 4,
        1, 0, 4,
        0, 3, 4
    };

    Window window(width, height, "Loom");
	Renderer renderer(window);

    // Create Shaders
    Shader shader("shaders/basic-vert.glsl", "shaders/basic-frag.glsl");
    Mesh mesh(vertices, indices);
    mesh.generate();

    Image img("images/test-img.png");

    auto material = std::make_shared<Material>(shader);
    material->setTexture("albedo", img.id());
    mesh.attach_material(material);

    Camera cam(45.0f, 0.01f, 1000.0f);
    cam.translate(glm::vec3(0.0f, -0.5f, -2.0f));
	cam.set_3d(true);

    // Create the main loop
    while (!window.should_window_close()) {
        renderer.clear(glm::vec3(0.07f, 0.13f, 0.17f));

        mesh.draw(cam);
        mesh.rotate(1.0f, glm::vec3(0.0f, 1.0f, 0.0f));

        window.poll();
        window.paint();
    }

    // Cleanup
    shader.free();
    mesh.free();
    img.free();

    return 0;
}
