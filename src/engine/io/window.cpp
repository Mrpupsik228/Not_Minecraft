#include "window.hpp"

#define GLFW_INCLUDE_NONE

#include <GLFW/glfw3.h>
#include <glad/glad.h>

Window::Window(uint16_t width, uint16_t height, const char *title, bool vsync): vsync(vsync) {
    glfwInit();
    this->window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    glfwMakeContextCurrent(this->window);

    // Load OpenGL functions
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    // Set swap interval after the context is current
    if (this->vsync) {
        glfwSwapInterval(1);
    } else {
        glfwSwapInterval(0);
    }

    // Initialize viewport
    glViewport(0, 0, width, height);

    // Register a framebuffer size callback to update the viewport on resize
    glfwSetFramebufferSizeCallback(this->window, [](GLFWwindow* /*win*/, int w, int h) {
        glViewport(0, 0, w, h);
    });
}

Window::~Window() {
    glfwTerminate();
}

GLFWwindow* Window::getHandle() const {
    return window;
}

glm::uvec2 Window::getSize() const {
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return glm::uvec2(width, height);
}

bool Window::isRunning() const {
    return !glfwWindowShouldClose(window);
}

void Window::swapBuffers() const {
    glfwSwapBuffers(window);
}

void Window::pollEvents() const {
    glfwPollEvents();
}
