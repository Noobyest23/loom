#ifndef LOOM_SHADER_H
#define LOOM_SHADER_H

#include <glad/glad.h>

class Shader {
    public:

    Shader(const char* vertexFile, const char* fragmentFile);

    void bind();
    void free();

    GLuint id() const; 

    private:

    void compile_errors(unsigned int shader, const char* type);
    GLuint _id;

};

#endif