#pragma once

#include <string>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// Represents a linked OpenGL shader program
class ShaderProgram {
public:
    // Construct program from vertex and fragment shader file paths
    ShaderProgram(const std::string& vertexPath, const std::string& fragmentPath);
    ~ShaderProgram();

    // Bind this shader program for rendering
    void use() const;

    // Get the OpenGL program ID
    unsigned int getId() const { return programId; }

    // Uniform setters
    void setMat4(const std::string& uniformName, const glm::mat4& matrix) const;
    void setVec3(const std::string& uniformName, const glm::vec3& vector) const;
    void setInt(const std::string& uniformName, int value) const;
    void setFloat(const std::string& uniformName, float value) const;

    // No copying
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

private:
    unsigned int programId;
};
