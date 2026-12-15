#ifndef LOOM_SHADER_H
#define LOOM_SHADER_H

#include <string>
#include "asset.h"

class Shader : public Asset {
    public:

    Shader();
    Shader(const char* vertex_file, const char* fragment_file);

    void bind();
    void free();

    unsigned int id() const; 


    protected:

    std::shared_ptr<Property> vertex_file;
    std::shared_ptr<Property> fragment_file;

    unsigned int shader_id;
    std::string vertexCode;
    std::string fragmentCode;
};

#endif