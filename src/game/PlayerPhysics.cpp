#include "PlayerPhysics.hpp"
#include <game/Chunk/ChunkManager.hpp>
#include <glm/glm.hpp>
#include <algorithm>
#include <vector>
#include <cmath>

PlayerPhysics::PlayerPhysics() {}

AABB PlayerPhysics::getCollider() const {
    glm::vec3 center = position + glm::vec3(0.0f, colliderSize.y * 0.5f, 0.0f);
    return AABB::fromCenterAndHalfSize(center, colliderSize * 0.5f);
}

void PlayerPhysics::applyMovement(const glm::vec3& inputVelocity, float dt) {
    velocity.x = inputVelocity.x;
    velocity.z = inputVelocity.z;
}

void PlayerPhysics::applyFreeMovement(const glm::vec3& movement, float dt) {
    position += movement * dt;
}

void PlayerPhysics::jump() {
    if (onGround) {
        velocity.y = jumpSpeed;
    }
}

void PlayerPhysics::update(float dt, ChunkManager* chunkManager) {
    if (!chunkManager || flyMode) return;

    // Apply gravity
    velocity.y -= gravity * dt;
    velocity.y = std::max(velocity.y, -maxFallSpeed);

    // Get player collider
    AABB playerBox = getCollider();

    // Get potential colliding blocks
    glm::vec3 swept = velocity * dt;
    AABB sweptBox = playerBox.expand(swept);

    int minX = static_cast<int>(std::floor(sweptBox.min.x)) - 1;
    int minY = static_cast<int>(std::floor(sweptBox.min.y)) - 1;
    int minZ = static_cast<int>(std::floor(sweptBox.min.z)) - 1;
    int maxX = static_cast<int>(std::ceil(sweptBox.max.x)) + 1;
    int maxY = static_cast<int>(std::ceil(sweptBox.max.y)) + 1;
    int maxZ = static_cast<int>(std::ceil(sweptBox.max.z)) + 1;

    // Collect block AABBs
    std::vector<AABB> blockBoxes;
    for (int bx = minX; bx <= maxX; ++bx) {
        for (int by = minY; by <= maxY; ++by) {
            for (int bz = minZ; bz <= maxZ; ++bz) {
                uint8_t block = chunkManager->getBlock(bx, by, bz);
                if (block != 0) {
                    AABB blockBox(
                        glm::vec3(bx, by, bz),
                        glm::vec3(bx + 1, by + 1, bz + 1)
                    );
                    blockBoxes.push_back(blockBox);
                }
            }
        }
    }

    // Clip velocity for each axis separately
    glm::vec3 movement = velocity * dt;

    // Y axis (vertical) first
    float moveY = movement.y;
    for (const AABB& box : blockBoxes) {
        moveY = playerBox.clipVelocityY(moveY, box);
    }
    position.y += moveY;
    playerBox = getCollider();

    // Check if on ground
    onGround = false;
    if (velocity.y <= 0.0f) {
        AABB testBox = playerBox;
        testBox.min.y -= 0.1f;
        testBox.max.y = playerBox.min.y + 0.05f;

        for (const AABB& box : blockBoxes) {
            if (testBox.intersects(box)) {
                onGround = true;
                velocity.y = 0.0f;
                break;
            }
        }
    }

    // Check if we hit ceiling
    if (movement.y > 0.0f && std::abs(moveY) < std::abs(movement.y)) {
        velocity.y = 0.0f;
    }

    // X axis
    float moveX = movement.x;
    for (const AABB& box : blockBoxes) {
        moveX = playerBox.clipVelocityX(moveX, box);
    }
    position.x += moveX;
    playerBox = getCollider();

    // Z axis
    float moveZ = movement.z;
    for (const AABB& box : blockBoxes) {
        moveZ = playerBox.clipVelocityZ(moveZ, box);
    }
    position.z += moveZ;
}
