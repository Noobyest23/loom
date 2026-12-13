#ifndef LOOM_RENDERER_H
#define LOOM_RENDERER_H

#include <glm/glm.hpp>

class Window;

class Renderer {
    public:

    Renderer(const Window& window);

    void clear(glm::vec3 clear_color);
    void resize(glm::ivec2 size);

    private:

    

};

#endif