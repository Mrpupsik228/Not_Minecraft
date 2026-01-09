#pragma once

#include <glm/ext/vector_uint2.hpp>
#include <cstdint>
#include <string>

class GLFWwindow;

class Window {
public:
    Window(uint16_t width, uint16_t height, const char *title, bool vsync = true);
    ~Window();

    void swapBuffers() const;
    void pollEvents() const;

    glm::uvec2 getSize() const;
    bool isRunning() const;
    // Expose the native GLFW window handle for subsystems that need it
    GLFWwindow* getHandle() const;
private:
    GLFWwindow* window;

    bool vsync;
};
