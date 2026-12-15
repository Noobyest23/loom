#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "silk.h"
#include "core/engine/engine.h"

int width = 800;
int height = 800;

int main() {
	std::cout << "Hello world!\n";
	
	Engine engine;
	engine.run();

    return 0;
}
