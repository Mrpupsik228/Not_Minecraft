#include "ShaderProgram.hpp"
#include "Shader.hpp"
#include <engine/utils/FileUtils.hpp>
#include <glad/glad.h>
#include <iostream>

ShaderProgram::ShaderProgram(const std::string& vertexPath, const std::string& fragmentPath)
    : programId(0)
{
    // Load shader source code from files
    std::string vertexSource = FileUtils::loadTextFile(vertexPath);
    std::string fragmentSource = FileUtils::loadTextFile(fragmentPath);

    // Compile individual shaders
    Shader vertexShader(GL_VERTEX_SHADER, vertexSource);
    Shader fragmentShader(GL_FRAGMENT_SHADER, fragmentSource);

    // Create and link shader program
    programId = glCreateProgram();
    glAttachShader(programId, vertexShader.getId());
    glAttachShader(programId, fragmentShader.getId());
    glLinkProgram(programId);

    // Check for linking errors
    GLint linkSuccess;
    glGetProgramiv(programId, GL_LINK_STATUS, &linkSuccess);

    if (!linkSuccess) {
        char infoLog[1024];
        glGetProgramInfoLog(programId, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "Shader program linking error: " << infoLog << std::endl;
    }

    // Shaders are automatically deleted when they go out of scope
}

ShaderProgram::~ShaderProgram() {
    if (programId) {
        glDeleteProgram(programId);
    }
}

void ShaderProgram::use() const {
    glUseProgram(programId);
}

void ShaderProgram::setMat4(const std::string& uniformName, const glm::mat4& matrix) const {
    GLint location = glGetUniformLocation(programId, uniformName.c_str());
    if (location >= 0) {
        glUniformMatrix4fv(location, 1, GL_FALSE, &matrix[0][0]);
    }
}

void ShaderProgram::setVec3(const std::string& uniformName, const glm::vec3& vector) const {
    GLint location = glGetUniformLocation(programId, uniformName.c_str());
    if (location >= 0) {
        glUniform3f(location, vector.x, vector.y, vector.z);
    }
}

void ShaderProgram::setInt(const std::string& uniformName, int value) const {
    GLint location = glGetUniformLocation(programId, uniformName.c_str());
    if (location >= 0) {
        glUniform1i(location, value);
    }
}

void ShaderProgram::setFloat(const std::string& uniformName, float value) const {
    GLint location = glGetUniformLocation(programId, uniformName.c_str());
    if (location >= 0) {
        glUniform1f(location, value);
    }
}
