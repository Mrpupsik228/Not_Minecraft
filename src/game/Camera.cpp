#include "Camera.hpp"
#include <engine/io/input.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

Camera::Camera() {}

void Camera::updateFromMouse(Input& input) {
    double mx, my;
    input.getCursorPos(mx, my);

    if (input.isMousePressed(GLFW_MOUSE_BUTTON_RIGHT)) {
        if (firstMouse) {
            prevMouseX = mx;
            prevMouseY = my;
            firstMouse = false;
        }

        double dx = mx - prevMouseX;
        double dy = prevMouseY - my; // reversed Y
        prevMouseX = mx;
        prevMouseY = my;

        const float sensitivity = 0.1f;
        yaw += static_cast<float>(dx) * sensitivity;
        pitch += static_cast<float>(dy) * sensitivity;
        pitch = glm::clamp(pitch, -89.0f, 89.0f);

        updateForwardVector();
    } else {
        firstMouse = true;
    }
}

void Camera::setPitch(float newPitch) {
    pitch = glm::clamp(newPitch, -89.0f, 89.0f);
    updateForwardVector();
}

void Camera::updateForwardVector() {
    float yawRad = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);
    forward.x = cos(yawRad) * cos(pitchRad);
    forward.y = sin(pitchRad);
    forward.z = sin(yawRad) * cos(pitchRad);
    forward = glm::normalize(forward);
}

glm::vec3 Camera::getRight() const {
    return glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
}
