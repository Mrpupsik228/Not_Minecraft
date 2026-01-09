#pragma once

#include <unordered_map>
#include <memory>
#include <cstdint>
#include <glm/vec3.hpp>
#include <future>
#include <vector>

#include "Chunk.hpp"
#include <engine/threading/ThreadPool.hpp>
#include <engine/graphics/mesh.hpp>

class Chunk;

class ChunkManager {
public:
    // viewRadius in chunks (Manhattan/radius used as square)
    explicit ChunkManager(int viewRadius = 3, int baseSeed = 1337);

    // Update loaded chunks centered around the given world-space camera position
    void update(const glm::vec3& camPos);

    // Render all loaded chunk meshes
    void render() const {
        for (auto &p : chunks) {
            if (Chunk* c = p.second.get()) {
                if (Mesh* m = c->getMesh()) m->render();
            }
        }
    }

    // Number of loaded chunks
    size_t loadedCount() const { return chunks.size(); }

    // Get block at world position (returns 0 if chunk not loaded)
    uint8_t getBlock(int worldX, int worldY, int worldZ) const;

    // Set block at world position and trigger remesh (returns false if chunk not loaded)
    bool setBlock(int worldX, int worldY, int worldZ, uint8_t blockId);

    // Raycast from origin in direction, returns true if hit with block position and face
    // maxDistance: maximum raycast distance in blocks
    // hitPos: filled with the block position that was hit
    // placePos: filled with the position where a new block should be placed (adjacent to hit)
    bool raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                 glm::ivec3& hitPos, glm::ivec3& placePos) const;

private:
    // helper to compute a 64-bit key from chunk coords
    static int64_t keyFromCoords(int cx, int cz) {
        return (static_cast<int64_t>(cx) << 32) ^ static_cast<uint32_t>(cz);
    }

    std::unordered_map<int64_t, std::unique_ptr<Chunk>> chunks;
    int viewRadius;
    int baseSeed;

    // ThreadPool for background generation/meshing
    ThreadPool pool;

    // Runtime diagnostics / metrics (updated from main thread)
    size_t delayedRebuilds{0};
    size_t proactiveGenerationsSubmitted{0};
    size_t totalMissingSnapshots{0};
    // histogram of neighbor snapshot completeness (0..9)
    size_t snapshotCompletenessHistogram[10]{};

    // Frame counter for periodic reporting
    size_t frameCounter{0};

    // A small per-frame cap on how many proactive generation requests we
    // will submit to satisfy missing required neighbor snapshots.
    static constexpr int PROACTIVE_GENERATE_PER_FRAME = 2;

    // pending jobs are tracked in the implementation file to avoid exposing Chunk::MeshData here
};
