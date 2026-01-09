#include "Player.hpp"
#include <game/Chunk/ChunkManager.hpp>
#include <engine/io/input.hpp>
#include <glm/glm.hpp>

Player::Player() {}

void Player::update(Input& input, float dt, ChunkManager* chunkManager) {
    // Update camera from mouse input
    camera.updateFromMouse(input);

    // Toggle fly mode with F
    if (input.justPressed(GLFW_KEY_F)) {
        physics.setFlyMode(!physics.isFlying());
    }

    // Get direction vectors
    glm::vec3 forward = camera.getForward();
    glm::vec3 right = camera.getRight();
    glm::vec3 forwardFlat = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));

    float currentSpeed = speed;
    if (input.isPressed(GLFW_KEY_LEFT_SHIFT)) currentSpeed *= 2.5f;

    if (physics.isFlying()) {
        // Flying controls
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 movement(0.0f);

        if (input.isPressed(GLFW_KEY_W)) movement += forward;
        if (input.isPressed(GLFW_KEY_S)) movement -= forward;
        if (input.isPressed(GLFW_KEY_A)) movement -= right;
        if (input.isPressed(GLFW_KEY_D)) movement += right;
        if (input.isPressed(GLFW_KEY_SPACE)) movement += up;
        if (input.isPressed(GLFW_KEY_LEFT_CONTROL)) movement -= up;

        if (glm::length(movement) > 0.0f) {
            movement = glm::normalize(movement);
        }

        physics.applyFreeMovement(movement * currentSpeed * 4.0f, dt);
    } else {
        // Walking controls with physics
        glm::vec3 inputVelocity(0.0f);

        if (input.isPressed(GLFW_KEY_W)) inputVelocity += forwardFlat;
        if (input.isPressed(GLFW_KEY_S)) inputVelocity -= forwardFlat;
        if (input.isPressed(GLFW_KEY_A)) inputVelocity -= right;
        if (input.isPressed(GLFW_KEY_D)) inputVelocity += right;

        if (glm::length(inputVelocity) > 0.0f) {
            inputVelocity = glm::normalize(inputVelocity) * currentSpeed;
        }

        physics.applyMovement(inputVelocity, dt);

        // Jumping
        if (input.justPressed(GLFW_KEY_SPACE)) {
            physics.jump();
        }

        // Apply physics
        if (chunkManager) {
            physics.update(dt, chunkManager);
        }
    }
}
