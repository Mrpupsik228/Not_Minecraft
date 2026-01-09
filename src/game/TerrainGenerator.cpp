#include "TerrainGenerator.hpp"
#include <FastNoise/FastNoise.h>
#include <algorithm>

TerrainGenerator::TerrainGenerator(int seed) : seed(seed) {}

void TerrainGenerator::generateChunk(std::vector<uint8_t>& voxels, int originX, int originZ,
                                      int sizeX, int sizeY, int sizeZ) const {
    // Multi-octave Perlin-like FBM to produce varied terrain
    auto perlin = FastNoise::New<FastNoise::Perlin>();
    const int octaves = 5;
    const float baseFreq = 0.005f;
    const float persistence = 0.5f; // amplitude multiplier per octave

    // 3D noise for caves - using multiple octaves for better connectivity
    auto caveNoise1 = FastNoise::New<FastNoise::Perlin>();
    auto caveNoise2 = FastNoise::New<FastNoise::Perlin>();
    const float caveFreq1 = 0.01f;  // Lower frequency = larger caves
    const float caveFreq2 = 0.07f;  // Higher frequency = detail
    const float caveThreshold = 0.55f; // Lower = more caves

    // First pass: generate terrain height and fill with blocks
    for (int x = 0; x < sizeX; ++x) {
        for (int z = 0; z < sizeZ; ++z) {
            float worldX = static_cast<float>(originX + x);
            float worldZ = static_cast<float>(originZ + z);

            float amplitude = 1.0f;
            float frequency = baseFreq;
            float total = 0.0f;
            float ampSum = 0.0f;

            for (int o = 0; o < octaves; ++o) {
                float s = perlin->GenSingle2D(worldX * frequency, worldZ * frequency, seed + o * 100);
                total += s * amplitude;
                ampSum += amplitude;
                amplitude *= persistence;
                frequency *= 2.0f;
            }

            // normalize to roughly -1..1
            float h = (ampSum > 0.0f) ? (total / ampSum) : 0.0f;

            // map to 0..sizeY and add a small plateau/sea-level
            int height = static_cast<int>((h * 0.5f + 0.5f) * (sizeY - 1));
            // apply a base sea level to avoid completely flat lowlands
            const int seaLevel = sizeY / 4;
            height = std::clamp(height + seaLevel/2, 0, sizeY - 1);

            for (int y = 0; y <= height; ++y) {
                // Use different block types based on depth from surface
                // Block IDs: 0=Air, 1=Stone, 2=Grass, 3=Dirt, 4=Cobblestone
                int depthFromSurface = height - y;

                if (depthFromSurface == 0) {
                    // Top layer: grass
                    voxels[idx(x,y,z,sizeY,sizeZ)] = 2;
                } else if (depthFromSurface <= 3) {
                    // Next 3 layers: dirt
                    voxels[idx(x,y,z,sizeY,sizeZ)] = 3;
                } else if (depthFromSurface <= 6 && (x + y + z) % 7 == 0) {
                    // Occasional cobblestone patches in upper stone
                    voxels[idx(x,y,z,sizeY,sizeZ)] = 4;
                } else {
                    // Deep layers: stone
                    voxels[idx(x,y,z,sizeY,sizeZ)] = 1;
                }
            }
        }
    }

    // Second pass: carve out caves using 3D noise with multiple frequencies
    for (int x = 0; x < sizeX; ++x) {
        for (int z = 0; z < sizeZ; ++z) {
            for (int y = 1; y < sizeY; ++y) {
                // Skip if already air or near surface (no caves in top layers)
                if (voxels[idx(x,y,z,sizeY,sizeZ)] == 0 || y > sizeY - 8) continue;

                float worldX = static_cast<float>(originX + x);
                float worldY = static_cast<float>(y);
                float worldZ = static_cast<float>(originZ + z);

                // Sample 3D noise at two different frequencies for better cave systems
                float caveValue1 = caveNoise1->GenSingle3D(
                    worldX * caveFreq1,
                    worldY * caveFreq1 * 0.5f, // Stretch vertically for horizontal tunnels
                    worldZ * caveFreq1,
                    seed + 9999
                );

                float caveValue2 = caveNoise2->GenSingle3D(
                    worldX * caveFreq2,
                    worldY * caveFreq2,
                    worldZ * caveFreq2,
                    seed + 8888
                );

                // Combine noise values for more interesting cave shapes
                float combinedCave = (caveValue1 * 0.7f + caveValue2 * 0.3f);

                // Add some vertical bias - easier to carve caves at lower depths
                float depthFactor = 1.0f - (static_cast<float>(y) / sizeY);
                combinedCave += depthFactor * 0.15f;

                // Carve out caves where combined noise exceeds threshold
                if (combinedCave > caveThreshold) {
                    voxels[idx(x,y,z,sizeY,sizeZ)] = 0; // Set to air
                }
            }
        }
    }

    // Third pass: generate trees on the surface
    auto treeNoise = FastNoise::New<FastNoise::Perlin>();
    const float treeFreq = 0.1f;
    const float treeDensity = 0.7f; // Higher = fewer trees

    for (int x = 1; x < sizeX - 1; ++x) {
        for (int z = 1; z < sizeZ - 1; ++z) {
            float worldX = static_cast<float>(originX + x);
            float worldZ = static_cast<float>(originZ + z);

            // Sample noise to determine if a tree should spawn here
            float treeValue = treeNoise->GenSingle2D(worldX * treeFreq, worldZ * treeFreq, seed + 7777);

            if (treeValue > treeDensity) {
                // Find the surface height at this location
                int surfaceY = -1;
                for (int y = sizeY - 1; y >= 0; --y) {
                    if (voxels[idx(x,y,z,sizeY,sizeZ)] == 2) { // Grass block
                        surfaceY = y;
                        break;
                    }
                }

                // Generate tree if surface found and has space
                if (surfaceY > 0 && surfaceY < sizeY - 7) {
                    generateTree(voxels, x, surfaceY + 1, z, sizeX, sizeY, sizeZ, originX, originZ);
                }
            }
        }
    }
}

void TerrainGenerator::generateTree(std::vector<uint8_t>& voxels, int x, int y, int z,
                                     int sizeX, int sizeY, int sizeZ, int originX, int originZ) const {
    // Improved tree structure - thin visible trunk with nice canopy
    // - Trunk: 5-7 blocks tall (log blocks, ID 6)
    // - Leaves: Rounded canopy shape starting higher (leaves blocks, ID 8)

    // Random trunk height (5-7 blocks)
    int trunkHeight = 5 + ((originX + x + originZ + z + seed) % 3);

    // Place trunk - full height visible
    for (int i = 0; i < trunkHeight; ++i) {
        int ty = y + i;
        if (ty >= sizeY) break;
        if (inBounds(x, ty, z, sizeX, sizeY, sizeZ)) {
            voxels[idx(x, ty, z, sizeY, sizeZ)] = 6; // Log block
        }
    }

    // Place leaves starting higher so more trunk is visible
    int canopyBase = y + trunkHeight - 1;

    // Bottom layer of canopy (smaller cross) - don't place leaves in center where trunk is
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            // Skip center for trunk
            if (dx == 0 && dz == 0) continue; // Keep trunk visible

            int lx = x + dx;
            int ly = canopyBase;
            int lz = z + dz;

            if (inBounds(lx, ly, lz, sizeX, sizeY, sizeZ) && voxels[idx(lx, ly, lz, sizeY, sizeZ)] == 0) {
                voxels[idx(lx, ly, lz, sizeY, sizeZ)] = 8;
            }
        }
    }

    // Middle layer (3x3) - also keep center clear
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            // Skip center for trunk
            if (dx == 0 && dz == 0) continue; // Keep trunk visible

            int lx = x + dx;
            int ly = canopyBase + 1;
            int lz = z + dz;

            if (inBounds(lx, ly, lz, sizeX, sizeY, sizeZ) && voxels[idx(lx, ly, lz, sizeY, sizeZ)] == 0) {
                voxels[idx(lx, ly, lz, sizeY, sizeZ)] = 8;
            }
        }
    }

    // Top layer (small cross) - trunk still visible
    for (int i = -1; i <= 1; ++i) {
        if (i != 0 && inBounds(x + i, canopyBase + 2, z, sizeX, sizeY, sizeZ) && voxels[idx(x + i, canopyBase + 2, z, sizeY, sizeZ)] == 0) {
            voxels[idx(x + i, canopyBase + 2, z, sizeY, sizeZ)] = 8;
        }
        if (i != 0 && inBounds(x, canopyBase + 2, z + i, sizeX, sizeY, sizeZ) && voxels[idx(x, canopyBase + 2, z + i, sizeY, sizeZ)] == 0) {
            voxels[idx(x, canopyBase + 2, z + i, sizeY, sizeZ)] = 8;
        }
    }

    // Very top - cap the trunk
    int topY = canopyBase + 3;
    if (topY < sizeY && inBounds(x, topY, z, sizeX, sizeY, sizeZ)) {
        voxels[idx(x, topY, z, sizeY, sizeZ)] = 8;
    }
}
