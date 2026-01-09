#pragma once

#include <glm/vec3.hpp>

class Input;

// Handles camera orientation and view direction
class Camera {
public:
    Camera();

    // Update camera orientation from mouse input
    void updateFromMouse(Input& input);

    // Get view direction vectors
    glm::vec3 getForward() const { return forward; }
    glm::vec3 getRight() const;
    glm::vec3 getUp() const { return glm::vec3(0.0f, 1.0f, 0.0f); }

    // Get current angles
    float getYaw() const { return yaw; }
    float getPitch() const { return pitch; }

    // Set angles
    void setYaw(float newYaw) { yaw = newYaw; updateForwardVector(); }
    void setPitch(float newPitch);

private:
    glm::vec3 forward{0.0f, 0.0f, -1.0f};
    float yaw{-90.0f};   // degrees
    float pitch{0.0f};   // degrees

    // Mouse tracking
    double prevMouseX{0.0};
    double prevMouseY{0.0};
    bool firstMouse{true};

    void updateForwardVector();
};
