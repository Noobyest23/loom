#ifndef LOOM_SHADER_H
#define LOOM_SHADER_H

#include "asset.h"

#include <cstdint>
#include <string>

class Shader : public Asset {
    public:

    Shader() = default;
    Shader(std::string vertex_file, std::string fragment_file);
    explicit Shader(std::string file);
    ~Shader() override;

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    std::string get_class_name() override { return "Shader"; }

    void upload();
    void load_sources(std::string vertex_path, std::string fragment_path);
    void bind() const;
    void free();

    uint32_t id() const { return shader_id; }
    const std::string& get_vertex_file() const { return vertex_file; }
    const std::string& get_fragment_file() const { return fragment_file; }
    void set_vertex_file(std::string path) { vertex_file = std::move(path); }
    void set_fragment_file(std::string path) { fragment_file = std::move(path); }

    protected:

    json on_save() override;
    void on_load(json& data) override;

    private:

    uint32_t shader_id = 0;
    std::string vertex_file;
    std::string fragment_file;
    std::string vertex_code;
    std::string fragment_code;
};

#endif
