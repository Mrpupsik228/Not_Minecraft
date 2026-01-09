#pragma once

#include <glm/vec3.hpp>
#include <algorithm>

// Axis-Aligned Bounding Box for 3D collision detection
class AABB {
public:
    glm::vec3 min;
    glm::vec3 max;

    AABB() : min(0.0f), max(0.0f) {}

    AABB(const glm::vec3& minBounds, const glm::vec3& maxBounds)
        : min(minBounds), max(maxBounds) {}

    // Factory method: create from center and half-size
    static AABB fromCenterAndHalfSize(const glm::vec3& center, const glm::vec3& halfSize) {
        return AABB(center - halfSize, center + halfSize);
    }

    // Check if this AABB intersects with another
    bool intersects(const AABB& other) const {
        return (min.x < other.max.x && max.x > other.min.x) &&
               (min.y < other.max.y && max.y > other.min.y) &&
               (min.z < other.max.z && max.z > other.min.z);
    }

    // Clip velocity on X axis to prevent penetration
    float clipVelocityX(float vx, const AABB& other) const {
        if (min.y >= other.max.y || max.y <= other.min.y ||
            min.z >= other.max.z || max.z <= other.min.z) {
            return vx; // No overlap on Y or Z, no clipping needed
        }

        const float bias = 0.001f;

        if (vx > 0.0f && max.x <= other.min.x) {
            // Moving right, check collision
            float maxMove = other.min.x - max.x;
            if (vx > maxMove) return maxMove - bias;
        } else if (vx < 0.0f && min.x >= other.max.x) {
            // Moving left, check collision
            float maxMove = other.max.x - min.x;
            if (vx < maxMove) return maxMove + bias;
        }

        return vx;
    }

    // Clip velocity on Y axis to prevent penetration
    float clipVelocityY(float vy, const AABB& other) const {
        if (min.x >= other.max.x || max.x <= other.min.x ||
            min.z >= other.max.z || max.z <= other.min.z) {
            return vy; // No overlap on X or Z, no clipping needed
        }

        const float bias = 0.001f;

        if (vy > 0.0f && max.y <= other.min.y) {
            // Moving up, check collision
            float maxMove = other.min.y - max.y;
            if (vy > maxMove) return maxMove - bias;
        } else if (vy < 0.0f && min.y >= other.max.y) {
            // Moving down, check collision
            float maxMove = other.max.y - min.y;
            if (vy < maxMove) return maxMove + bias;
        }

        return vy;
    }

    // Clip velocity on Z axis to prevent penetration
    float clipVelocityZ(float vz, const AABB& other) const {
        if (min.x >= other.max.x || max.x <= other.min.x ||
            min.y >= other.max.y || max.y <= other.min.y) {
            return vz; // No overlap on X or Y, no clipping needed
        }

        const float bias = 0.001f;

        if (vz > 0.0f && max.z <= other.min.z) {
            // Moving forward, check collision
            float maxMove = other.min.z - max.z;
            if (vz > maxMove) return maxMove - bias;
        } else if (vz < 0.0f && min.z >= other.max.z) {
            // Moving backward, check collision
            float maxMove = other.max.z - min.z;
            if (vz < maxMove) return maxMove + bias;
        }

        return vz;
    }

    // Expand AABB by velocity to get swept AABB
    AABB expand(const glm::vec3& velocity) const {
        AABB swept = *this;
        if (velocity.x > 0.0f) swept.max.x += velocity.x;
        else swept.min.x += velocity.x;
        if (velocity.y > 0.0f) swept.max.y += velocity.y;
        else swept.min.y += velocity.y;
        if (velocity.z > 0.0f) swept.max.z += velocity.z;
        else swept.min.z += velocity.z;
        return swept;
    }

    // Get center of AABB
    glm::vec3 getCenter() const {
        return (min + max) * 0.5f;
    }

    // Get size of AABB
    glm::vec3 getSize() const {
        return max - min;
    }

    // Move AABB by offset
    void move(const glm::vec3& offset) {
        min += offset;
        max += offset;
    }

    // Set center position
    void setCenter(const glm::vec3& center) {
        glm::vec3 halfSize = (max - min) * 0.5f;
        min = center - halfSize;
        max = center + halfSize;
    }
};
