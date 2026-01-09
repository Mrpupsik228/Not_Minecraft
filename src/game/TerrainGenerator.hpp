#pragma once

#include <vector>
#include <cstdint>

// Responsible for procedural terrain generation using noise functions
class TerrainGenerator {
public:
    explicit TerrainGenerator(int seed);

    // Generate voxel data for a chunk at given origin
    // voxels: output buffer (sizeX * sizeY * sizeZ)
    // originX, originZ: world coordinates of chunk origin
    // sizeX, sizeY, sizeZ: chunk dimensions
    void generateChunk(std::vector<uint8_t>& voxels, int originX, int originZ,
                       int sizeX, int sizeY, int sizeZ) const;

private:
    int seed;

    // Helper to generate a tree at local chunk coordinates
    void generateTree(std::vector<uint8_t>& voxels, int x, int y, int z,
                      int sizeX, int sizeY, int sizeZ, int originX, int originZ) const;

    // Helper functions for indexing and bounds checking
    inline int idx(int x, int y, int z, int sizeY, int sizeZ) const {
        return (x * sizeY + y) * sizeZ + z;
    }

    inline bool inBounds(int x, int y, int z, int sizeX, int sizeY, int sizeZ) const {
        return x >= 0 && x < sizeX && y >= 0 && y < sizeY && z >= 0 && z < sizeZ;
    }
};
