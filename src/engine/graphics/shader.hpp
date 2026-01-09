#pragma once

#include <string>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// Represents a single GL shader object (vertex/fragment/etc.)
class Shader {
public:
    // Construct from shader type (GL_VERTEX_SHADER, GL_FRAGMENT_SHADER, ...)
    Shader(unsigned int type, const std::string& source);
    ~Shader();

    unsigned int id() const { return id_; }

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&&) noexcept;
    Shader& operator=(Shader&&) noexcept;

private:
    unsigned int id_{0};
};

// Represents a linked shader program composed of multiple Shader objects
class ShaderProgram {
public:
    // Construct program from vertex and fragment shader source files
    ShaderProgram(const std::string& vertPath, const std::string& fragPath);
    ~ShaderProgram();

    void use() const;
    unsigned int id() const { return program_; }

    void setMat4(const std::string& name, const glm::mat4& m) const;
    void setVec3(const std::string& name, const glm::vec3& v) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

private:
    unsigned int program_{0};
    static std::string loadFile(const std::string& path);
};
