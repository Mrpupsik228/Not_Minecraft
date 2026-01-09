#pragma once

#include <string>

// Represents a single OpenGL shader object (vertex/fragment/etc.)
class Shader {
public:
    // Construct shader from type and source code
    Shader(unsigned int shaderType, const std::string& sourceCode);
    ~Shader();

    unsigned int getId() const { return shaderId; }

    // No copying
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Allow moving
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

private:
    unsigned int shaderId;
};
