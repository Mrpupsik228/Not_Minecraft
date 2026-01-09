#pragma once

#include <memory>
#include <vector>
#include <cstdint>
#include <array>
#include <glm/vec3.hpp>

class Mesh;

class Chunk {
public:
    // Chunk dimensions
    static constexpr int sizeX = 16;
    static constexpr int sizeY = 64;
    static constexpr int sizeZ = 16;

    // Construct a chunk at world origin (ox,0,oz)
    Chunk(int ox, int oz, int seed = 1337);

    // Set seed for terrain generation (used by generate())
    void setSeed(int newSeed) { seed = newSeed; }

    // Generate voxel data from noise and build mesh
    void generate();

    // Build CPU-side mesh data (thread-safe: does not touch GL)
    struct MeshData {
        std::vector<float> vertices;
        std::vector<uint32_t> normals;
        std::vector<uint32_t> ambient;  // Fixed typo: was "ambiant"
        std::vector<float> uvs;  // Texture coordinates (2 floats per vertex)
        int originX{0};
        int originZ{0};
        bool valid{false};
        // optional voxel snapshot: if non-empty, upload will replace chunk voxels
        std::vector<uint8_t> voxels;
        // per-face counts for diagnostics: +X,-X,+Y,-Y,+Z,-Z
        std::array<int,6> faceCounts{};
    };

    // Build mesh data on worker thread (no GL calls)
    MeshData buildMeshData();

    // Build mesh data from a voxel snapshot. Voxels are taken by value so
    // they can be moved from the worker into the resulting MeshData.
    static MeshData buildMeshDataFromVoxels(std::vector<uint8_t> voxels, int originX, int originZ);

    // Snapshot of neighbor chunk's voxels relative to a target chunk.
    struct NeighborSnapshot {
        // offset in chunk coords: -1, 0, or 1
        int offsetX{0};
        int offsetZ{0};
        // voxel buffer for the neighbor chunk (sizeX * sizeY * sizeZ)
        std::vector<uint8_t> voxels;
    };

    // Build mesh data from a voxel snapshot while also considering neighboring
    // chunks' voxels to avoid emitting internal faces at chunk borders. The
    // `neighbors` vector should contain snapshots with offsets in {-1,0,1}
    // for X and Z relative to the target chunk.
    // If `seed` is provided (>0), the function will generate missing neighbor
    // voxel snapshots deterministically on the worker thread using the same
    // generation logic so meshes are consistent even when a neighbor hasn't
    // been uploaded yet.
    static MeshData buildMeshDataFromVoxelsWithNeighbors(std::vector<uint8_t> voxels, int originX, int originZ, const std::vector<NeighborSnapshot>& neighbors, int seed = 0);

    // Upload mesh data on the main thread (creates GL Mesh).
    // Returns true if the chunk's voxel buffer changed as a result.
    bool uploadMeshData(MeshData&& data);

    // Destructor is defined in the implementation file so the complete type
    // `Mesh` is available when destroying the unique_ptr (avoids requiring
    // a complete Mesh type in translation units that only include this header).
    ~Chunk();

    // Synchronous wrapper that builds mesh data and uploads it on the main thread
    void buildMesh();

    // Return mesh pointer for rendering (may be nullptr until built)
    Mesh* getMesh() const { return mesh.get(); }

    // Return a copy of the voxel buffer (safe for multithreaded job submission)
    std::vector<uint8_t> getVoxelsCopy() const { return voxels; }

    // Get chunk origin in world coords (x,y,z)
    glm::ivec3 getOrigin() const { return glm::ivec3(originX, 0, originZ); }

private:
    int originX, originZ;
    int seed;

    // voxel occupancy: sizeX * sizeY * sizeZ, true = solid
    std::vector<uint8_t> voxels;

    std::unique_ptr<Mesh> mesh;

    // Incremented whenever the chunk's voxel buffer changes (used to cancel stale jobs)
    uint64_t generation{0};
    // last computed per-face counts for diagnostics
    std::array<int,6> lastFaceCounts{};

public:
    // Return the current generation counter
    uint64_t getGeneration() const { return generation; }

    inline int idx(int x, int y, int z) const { return (x * sizeY + y) * sizeZ + z; }
    inline bool inBounds(int x, int y, int z) const {
        return x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ;
    }
public:
    const std::array<int,6>& getLastFaceCounts() const { return lastFaceCounts; }
};
