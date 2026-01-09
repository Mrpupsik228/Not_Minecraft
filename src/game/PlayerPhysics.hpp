#pragma once

#include <glm/vec3.hpp>
#include <engine/physics/AABB.hpp>

class ChunkManager;

// Handles player physics, collision, and movement
class PlayerPhysics {
public:
    PlayerPhysics();

    // Update physics (gravity, collision)
    void update(float dt, ChunkManager* chunkManager);

    // Apply movement (affected by physics)
    void applyMovement(const glm::vec3& inputVelocity, float dt);

    // Apply movement without physics (fly mode)
    void applyFreeMovement(const glm::vec3& movement, float dt);

    // Jump if on ground
    void jump();

    // Getters
    glm::vec3 getPosition() const { return position; }
    glm::vec3 getEyePosition() const { return position + glm::vec3(0.0f, 1.62f, 0.0f); }
    glm::vec3 getVelocity() const { return velocity; }
    AABB getCollider() const;
    bool isOnGround() const { return onGround; }

    // Setters
    void setPosition(const glm::vec3& pos) { position = pos; }
    void setFlyMode(bool flying) { flyMode = flying; if (flying) velocity.y = 0.0f; }
    bool isFlying() const { return flyMode; }

private:
    glm::vec3 position{8.0f, 40.0f, 8.0f};
    glm::vec3 velocity{0.0f, 0.0f, 0.0f};

    // Physics parameters
    bool flyMode{false};
    bool onGround{false};
    const float gravity{25.0f};
    const float maxFallSpeed{50.0f};
    const float jumpSpeed{8.0f};

    // Collision box
    const glm::vec3 colliderSize{0.6f, 1.8f, 0.6f}; // Width, Height, Depth
};
