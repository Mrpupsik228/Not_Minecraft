#pragma once

#include <glm/vec3.hpp>
#include <engine/physics/AABB.hpp>
#include "Camera.hpp"
#include "PlayerPhysics.hpp"

class Input;
class ChunkManager;

// Player controller - composes Camera and PlayerPhysics
class Player {
public:
    Player();

    // Update player state from input and dt
    void update(Input& input, float dt, ChunkManager* chunkManager = nullptr);

    // Accessors
    glm::vec3 getPosition() const { return physics.getPosition(); }
    glm::vec3 getEyePosition() const { return physics.getEyePosition(); }
    glm::vec3 getForward() const { return camera.getForward(); }
    AABB getCollider() const { return physics.getCollider(); }

    void setFlyMode(bool flying) { physics.setFlyMode(flying); }
    bool isFlying() const { return physics.isFlying(); }
    bool isOnGround() const { return physics.isOnGround(); }

    // Access to components
    Camera& getCamera() { return camera; }
    const Camera& getCamera() const { return camera; }
    PlayerPhysics& getPhysics() { return physics; }
    const PlayerPhysics& getPhysics() const { return physics; }

private:
    Camera camera;
    PlayerPhysics physics;
    float speed{5.0f}; // units per second (walking speed)
};
