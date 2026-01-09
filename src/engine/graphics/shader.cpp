#include "shader.hpp"

#include <glad/glad.h>
#include <fstream>
#include <sstream>
#include <iostream>
// Helper to load a file into a string
static std::string loadFileInternal(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::cerr << "Failed to open shader file: " << path << std::endl;
        return std::string();
    }
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// --- Shader (single shader object) ---
Shader::Shader(unsigned int type, const std::string& source) {
    id_ = glCreateShader(static_cast<GLenum>(type));
    const char* s = source.c_str();
    glShaderSource(id_, 1, &s, nullptr);
    glCompileShader(id_);

    GLint success;
    glGetShaderiv(id_, GL_COMPILE_STATUS, &success);
    if (!success) {
        char info[1024];
        glGetShaderInfoLog(id_, sizeof(info), nullptr, info);
        std::cerr << "Shader compile error: " << info << std::endl;
    }
}

Shader::~Shader() {
    if (id_) glDeleteShader(id_);
}

Shader::Shader(Shader&& o) noexcept { id_ = o.id_; o.id_ = 0; }
Shader& Shader::operator=(Shader&& o) noexcept { if (this != &o) { if (id_) glDeleteShader(id_); id_ = o.id_; o.id_ = 0; } return *this; }

// --- ShaderProgram (linking and uniforms) ---
ShaderProgram::ShaderProgram(const std::string& vertPath, const std::string& fragPath) {
    std::string vertSrc = loadFileInternal(vertPath);
    std::string fragSrc = loadFileInternal(fragPath);

    Shader v(GL_VERTEX_SHADER, vertSrc);
    Shader f(GL_FRAGMENT_SHADER, fragSrc);

    program_ = glCreateProgram();
    glAttachShader(program_, v.id());
    glAttachShader(program_, f.id());
    glLinkProgram(program_);

    GLint success;
    glGetProgramiv(program_, GL_LINK_STATUS, &success);
    if (!success) {
        char info[1024];
        glGetProgramInfoLog(program_, sizeof(info), nullptr, info);
        std::cerr << "Shader link error: " << info << std::endl;
    }

    // shaders will be deleted in their destructors when leaving scope
}

ShaderProgram::~ShaderProgram() {
    if (program_) glDeleteProgram(program_);
}

void ShaderProgram::use() const { glUseProgram(program_); }

void ShaderProgram::setMat4(const std::string& name, const glm::mat4& m) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, &m[0][0]);
}

void ShaderProgram::setVec3(const std::string& name, const glm::vec3& v) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    if (loc >= 0) glUniform3f(loc, v.x, v.y, v.z);
}

void ShaderProgram::setInt(const std::string& name, int value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    if (loc >= 0) glUniform1i(loc, value);
}

void ShaderProgram::setFloat(const std::string& name, float value) const {
    GLint loc = glGetUniformLocation(program_, name.c_str());
    if (loc >= 0) glUniform1f(loc, value);
}

std::string ShaderProgram::loadFile(const std::string& path) {
    return loadFileInternal(path);
}
