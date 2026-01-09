#include "Shader.hpp"
#include <glad/glad.h>
#include <iostream>

Shader::Shader(unsigned int shaderType, const std::string& sourceCode)
    : shaderId(0)
{
    shaderId = glCreateShader(static_cast<GLenum>(shaderType));
    const char* source = sourceCode.c_str();
    glShaderSource(shaderId, 1, &source, nullptr);
    glCompileShader(shaderId);

    // Check for compilation errors
    GLint compileSuccess;
    glGetShaderiv(shaderId, GL_COMPILE_STATUS, &compileSuccess);

    if (!compileSuccess) {
        char infoLog[1024];
        glGetShaderInfoLog(shaderId, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "Shader compilation error: " << infoLog << std::endl;
    }
}

Shader::~Shader() {
    if (shaderId) {
        glDeleteShader(shaderId);
    }
}

Shader::Shader(Shader&& other) noexcept
    : shaderId(other.shaderId)
{
    other.shaderId = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (shaderId) {
            glDeleteShader(shaderId);
        }
        shaderId = other.shaderId;
        other.shaderId = 0;
    }
    return *this;
}
