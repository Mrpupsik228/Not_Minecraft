#include "Chunk.hpp"
#include "../Block/BlockRegistry.hpp"
#include "../../engine/graphics/MeshGeometry.hpp"
#include "../rendering/AmbientOcclusion.hpp"
#include "../TerrainGenerator.hpp"

#include <engine/graphics/mesh.hpp>
#include <glm/vec3.hpp>
#include <map>
#include <glm/geometric.hpp>
#include <vector>
#include <memory>
#include <cstring>
#include <iostream>

// NOTE: Geometry constants and AO calculation have been moved to utility headers:
// - MeshGeometry.hpp for cube vertices and face indices
// - AmbientOcclusion.hpp for AO calculation functions
// This eliminates duplication across multiple mesh building methods

Chunk::Chunk(int ox, int oz, int seed)
    : originX(ox), originZ(oz), seed(seed)
{
    voxels.assign(sizeX * sizeY * sizeZ, 0);
}

Chunk::~Chunk() = default;

void Chunk::generate() {
    static TerrainGenerator generator(seed);
    generator.generateChunk(voxels, originX, originZ, sizeX, sizeY, sizeZ);
}

Chunk::MeshData Chunk::buildMeshData() {
    MeshData out;
    out.originX = originX;
    out.originZ = originZ;

    std::vector<float> vertices;
    std::vector<uint32_t> normals;
    std::vector<uint32_t> ambient;
    std::vector<float> uvs;

    int faceCounts[6] = {0,0,0,0,0,0};

    auto& registry = BlockRegistry::instance();

    auto pushVertex = [&](const glm::vec3& v, uint32_t n, uint32_t a, float u, float v_coord) {
        vertices.push_back(v.x + originX);
        vertices.push_back(v.y);
        vertices.push_back(v.z + originZ);
        normals.push_back(n);
        ambient.push_back(a);
        uvs.push_back(u);
        uvs.push_back(v_coord);
    };

    // Sample function for AO calculation
    auto sample = [&](int sx, int sy, int sz) -> bool {
        if (!inBounds(sx, sy, sz)) return false;
        return voxels[idx(sx, sy, sz)] != 0;
    };

    for (int x = 0; x < sizeX; ++x) {
        for (int y = 0; y < sizeY; ++y) {
            for (int z = 0; z < sizeZ; ++z) {
                uint8_t blockId = voxels[idx(x,y,z)];
                if (blockId == 0) continue; // Air block

                // Get block definition for UV coordinates
                const BlockDef* blockDef = registry.getBlock(blockId);
                if (!blockDef) blockDef = registry.getBlock(1); // Fallback to stone

                // For each of 6 faces, if neighbor empty then add face
                for (int f = 0; f < 6; ++f) {
                    int nx = x + (f==0?1:(f==1?-1:0));
                    int ny = y + (f==2?1:(f==3?-1:0));
                    int nz = z + (f==4?1:(f==5?-1:0));
                    uint8_t neighbourId = inBounds(nx,ny,nz) ? voxels[idx(nx,ny,nz)] : 0;
                    // Only render face if neighbor is transparent (air or glass)
                    if (neighbourId != 0 && registry.isOpaque(neighbourId)) continue;

                    // increment face counter for debug
                    ++faceCounts[f];

                    // Get UV coordinates for this face
                    const FaceUV& faceUV = blockDef->faceUVs[f];

                    // Calculate smooth ambient occlusion for each vertex
                    auto ao = AmbientOcclusion::calculateFaceAO(x, y, z, f, sample);

                    // Base brightness for this face (top faces are naturally brighter)
                    uint32_t baseBrightness = (f==2) ? 255u : 240u;

                    // Map AO values (0-3) to brightness multipliers (0.7 to 1.0)
                    auto aoToBrightness = [baseBrightness](int aoValue) -> uint32_t {
                        float factor = 0.7f + (aoValue / 3.0f) * 0.3f;
                        uint32_t brightness = static_cast<uint32_t>(baseBrightness * factor);
                        return std::max(brightness, 150u); // Never go below 150 (safety)
                    };

                    uint32_t amb0 = aoToBrightness(ao[0]);
                    uint32_t amb1 = aoToBrightness(ao[1]);
                    uint32_t amb2 = aoToBrightness(ao[2]);
                    uint32_t amb3 = aoToBrightness(ao[3]);

                    // Add quad (two triangles) but ensure winding matches expected outward normal
                    const int* q = MeshGeometry::faceIndices[f];
                    glm::vec3 v0 = MeshGeometry::cubeVertices[q[0]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v1 = MeshGeometry::cubeVertices[q[1]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v2 = MeshGeometry::cubeVertices[q[2]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v3 = MeshGeometry::cubeVertices[q[3]] + glm::vec3((float)x, (float)y, (float)z);

                    // Expected normal for this face (matches shader mapping)
                    static const glm::vec3 expectedNormals[6] = {
                        glm::vec3( 1.0f,  0.0f,  0.0f), // +X
                        glm::vec3(-1.0f,  0.0f,  0.0f), // -X
                        glm::vec3( 0.0f,  1.0f,  0.0f), // +Y
                        glm::vec3( 0.0f, -1.0f,  0.0f), // -Y
                        glm::vec3( 0.0f,  0.0f,  1.0f), // +Z
                        glm::vec3( 0.0f,  0.0f, -1.0f)  // -Z
                    };

                    // Compute triangle normal of first triangle (v0,v1,v2)
                    glm::vec3 triNormal = glm::cross(v1 - v0, v2 - v0);
                    float d = glm::dot(triNormal, expectedNormals[f]);

                    // UV coordinates for the quad corners (matching vertex order in MeshGeometry::faceIndices)
                    // v0=bottom-left, v1=top-left, v2=top-right, v3=bottom-right
                    float u0 = faceUV.uMin, v0_uv = faceUV.vMin;
                    float u1 = faceUV.uMin, v1_uv = faceUV.vMax;
                    float u2 = faceUV.uMax, v2_uv = faceUV.vMax;
                    float u3 = faceUV.uMax, v3_uv = faceUV.vMin;

                    if (d >= 0.0f) {
                        // normal points outward as expected -> use v0,v1,v2 and v2,v3,v0
                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);

                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);
                    } else {
                        // winding is reversed; flip triangle order so normal faces outward
                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);

                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);
                    }
                }
            }
        }
    }

    if (!vertices.empty()) {
        out.vertices = std::move(vertices);
        out.normals = std::move(normals);
        out.ambient = std::move(ambient);
        out.uvs = std::move(uvs);
        // move voxel ownership into MeshData so placeholder chunk can adopt it
        out.voxels = std::move(this->voxels);
        for (int i=0;i<6;++i) out.faceCounts[i]=faceCounts[i];
        out.valid = true;
    } else {
        out.valid = false;
    }

    return out;
}

Chunk::MeshData Chunk::buildMeshDataFromVoxels(std::vector<uint8_t> voxels, int originX, int originZ) {
    MeshData out;
    out.originX = originX;
    out.originZ = originZ;

    // Defensive: if the provided voxel snapshot is empty, bail out early.
    // This can happen if the caller moved-from the vector (e.g., when
    // staging jobs) and prevents downstream indexing assertions in the
    // meshing logic.
    if (voxels.empty()) {
        std::cerr << "Chunk::buildMeshDataFromVoxelsWithNeighbors: received empty voxel snapshot for origin (" << originX << "," << originZ << ") - returning invalid MeshData" << std::endl;
        out.valid = false;
        return out;
    }

    std::vector<float> vertices;
    std::vector<uint32_t> normals;
    std::vector<uint32_t> ambient;

    int faceCounts[6] = {0,0,0,0,0,0};

    auto idxLocal = [](int x, int y, int z) {
        return (x * Chunk::sizeY + y) * Chunk::sizeZ + z;
    };

    auto inBoundsLocal = [](int x, int y, int z) {
        return x >= 0 && x < Chunk::sizeX && y >= 0 && y < Chunk::sizeY && z >= 0 && z < Chunk::sizeZ;
    };

    std::vector<float> uvs;
    auto& registry = BlockRegistry::instance();

    auto pushVertex = [&](const glm::vec3& v, uint32_t n, uint32_t a, float u, float v_coord) {
        vertices.push_back(v.x + originX);
        vertices.push_back(v.y);
        vertices.push_back(v.z + originZ);
        normals.push_back(n);
        ambient.push_back(a);
        uvs.push_back(u);
        uvs.push_back(v_coord);
    };

    // Sample function for AO calculation
    auto sample = [&](int sx, int sy, int sz) -> bool {
        if (!inBoundsLocal(sx, sy, sz)) return false;
        return voxels[idxLocal(sx, sy, sz)] != 0;
    };

    for (int x = 0; x < sizeX; ++x) {
        for (int y = 0; y < sizeY; ++y) {
            for (int z = 0; z < sizeZ; ++z) {
                uint8_t blockId = voxels[idxLocal(x,y,z)];
                if (blockId == 0) continue;

                const BlockDef* blockDef = registry.getBlock(blockId);
                if (!blockDef) blockDef = registry.getBlock(1);

                for (int f = 0; f < 6; ++f) {
                    int nx = x + (f==0?1:(f==1?-1:0));
                    int ny = y + (f==2?1:(f==3?-1:0));
                    int nz = z + (f==4?1:(f==5?-1:0));
                    uint8_t neighbourId = inBoundsLocal(nx,ny,nz) ? voxels[idxLocal(nx,ny,nz)] : 0;
                    if (neighbourId != 0 && registry.isOpaque(neighbourId)) continue;

                    ++faceCounts[f];

                    const FaceUV& faceUV = blockDef->faceUVs[f];

                    auto ao = AmbientOcclusion::calculateFaceAO(x, y, z, f, sample);
                    uint32_t baseBrightness = (f==2) ? 255u : 240u;
                    auto aoToBrightness = [baseBrightness](int aoValue) -> uint32_t {
                        float factor = 0.7f + (aoValue / 3.0f) * 0.3f;
                        uint32_t brightness = static_cast<uint32_t>(baseBrightness * factor);
                        return std::max(brightness, 150u); // Never go below 150 (safety)
                    };
                    uint32_t amb0 = aoToBrightness(ao[0]);
                    uint32_t amb1 = aoToBrightness(ao[1]);
                    uint32_t amb2 = aoToBrightness(ao[2]);
                    uint32_t amb3 = aoToBrightness(ao[3]);
                    const int* q = MeshGeometry::faceIndices[f];
                    glm::vec3 v0 = MeshGeometry::cubeVertices[q[0]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v1 = MeshGeometry::cubeVertices[q[1]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v2 = MeshGeometry::cubeVertices[q[2]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v3 = MeshGeometry::cubeVertices[q[3]] + glm::vec3((float)x, (float)y, (float)z);

                    static const glm::vec3 expectedNormals[6] = {
                        glm::vec3( 1.0f,  0.0f,  0.0f),
                        glm::vec3(-1.0f,  0.0f,  0.0f),
                        glm::vec3( 0.0f,  1.0f,  0.0f),
                        glm::vec3( 0.0f, -1.0f,  0.0f),
                        glm::vec3( 0.0f,  0.0f,  1.0f),
                        glm::vec3( 0.0f,  0.0f, -1.0f)
                    };

                    glm::vec3 triNormal = glm::cross(v1 - v0, v2 - v0);
                    float d = glm::dot(triNormal, expectedNormals[f]);

                    float u0 = faceUV.uMin, v0_uv = faceUV.vMin;
                    float u1 = faceUV.uMin, v1_uv = faceUV.vMax;
                    float u2 = faceUV.uMax, v2_uv = faceUV.vMax;
                    float u3 = faceUV.uMax, v3_uv = faceUV.vMin;

                    if (d >= 0.0f) {
                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);

                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);
                    } else {
                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);

                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);
                    }
                }
            }
        }
    }

    if (!vertices.empty()) {
        out.vertices = std::move(vertices);
        out.normals = std::move(normals);
        out.ambient = std::move(ambient);
        out.uvs = std::move(uvs);
        // move voxel snapshot into MeshData so uploader can decide if it changed
        out.voxels = std::move(voxels);
        for (int i=0;i<6;++i) out.faceCounts[i]=faceCounts[i];
        out.valid = true;
    } else {
        out.valid = false;
    }

    return out;
}

Chunk::MeshData Chunk::buildMeshDataFromVoxelsWithNeighbors(std::vector<uint8_t> voxels, int originX, int originZ, const std::vector<NeighborSnapshot>& neighbors, int seed) {
    // This implementation reuses the single-chunk meshing logic but when an
    // adjacent sample falls outside the local bounds it will consult the
    // provided neighbor snapshots (if present) instead of treating the
    // location as empty. This removes seams at chunk faces and corners when
    // neighbor snapshots are available.
    MeshData out;
    out.originX = originX;
    out.originZ = originZ;

    std::vector<float> vertices;
    std::vector<uint32_t> normals;
    std::vector<uint32_t> ambient;
    std::vector<float> uvs;

    int faceCounts[6] = {0,0,0,0,0,0};

    auto& registry = BlockRegistry::instance();

    auto idxLocal = [](int x, int y, int z) {
        return (x * Chunk::sizeY + y) * Chunk::sizeZ + z;
    };

    auto inBoundsLocal = [](int x, int y, int z) {
        return x >= 0 && x < Chunk::sizeX && y >= 0 && y < Chunk::sizeY && z >= 0 && z < Chunk::sizeZ;
    };

    // Helper to sample a voxel from the local voxels or from neighbor snapshots.
    // If a neighbor snapshot is not provided for a requested offset, we will
    // lazily generate a neighbor voxel buffer deterministically using the
    // same generation logic (seed). Generated neighbor buffers are cached
    // *per-call* and keyed by the absolute neighbor origin so different
    // chunks do not erroneously reuse the same generated buffer (which
    // previously caused inconsistent neighbor sampling and visible seams).
    std::map<std::pair<int,int>, std::vector<uint8_t>> genCache;
    auto sample = [&](int x, int y, int z) -> uint8_t {
        if (inBoundsLocal(x,y,z)) return voxels[idxLocal(x,y,z)];

        // determine neighbor chunk offsets and local coords within that neighbor
        int nxChunk = 0, nzChunk = 0;
        int lx = x, lz = z;
        if (x < 0) { nxChunk = -1; lx = x + Chunk::sizeX; }
        else if (x >= Chunk::sizeX) { nxChunk = 1; lx = x - Chunk::sizeX; }
        if (z < 0) { nzChunk = -1; lz = z + Chunk::sizeZ; }
        else if (z >= Chunk::sizeZ) { nzChunk = 1; lz = z - Chunk::sizeZ; }

        // look up snapshot with matching offsets
        for (const auto &ns : neighbors) {
            if (ns.offsetX == nxChunk && ns.offsetZ == nzChunk) {
                // bounds check
                if (lx >= 0 && lx < Chunk::sizeX && y >= 0 && y < Chunk::sizeY && lz >= 0 && lz < Chunk::sizeZ) {
                    size_t idx = idxLocal(lx,y,lz);
                    // Defensive: verify snapshot buffer looks sane before indexing
                    size_t expected = static_cast<size_t>(Chunk::sizeX) * Chunk::sizeY * Chunk::sizeZ;
                    if (ns.voxels.size() != expected) {
                        std::cerr << "Chunk::buildMeshDataFromVoxelsWithNeighbors: neighbor snapshot size incorrect (expected " << expected << " got " << ns.voxels.size() << ") - treating as empty" << std::endl;
                        return 0;
                    }
                    if (idx >= ns.voxels.size()) {
                        std::cerr << "Chunk::buildMeshDataFromVoxelsWithNeighbors: computed neighbor index out-of-bounds - treating as empty" << std::endl;
                        return 0;
                    }
                    return ns.voxels[idx];
                } else return 0;
            }
        }

        // If seed <= 0, we won't generate missing neighbors.
        if (seed <= 0) return 0;

        // generate neighbor deterministically for the missing offset (and cache it)
        int neighOriginX = originX + nxChunk * Chunk::sizeX;
        int neighOriginZ = originZ + nzChunk * Chunk::sizeZ;
        auto key = std::make_pair(neighOriginX, neighOriginZ);
        auto it = genCache.find(key);
        if (it == genCache.end()) {
            Chunk tmp(neighOriginX, neighOriginZ, seed);
            tmp.generate();
            auto vox = tmp.getVoxelsCopy();
            it = genCache.emplace(key, std::move(vox)).first;
        }
        // bounds check and sample from generated neighbor
        if (lx >= 0 && lx < Chunk::sizeX && y >= 0 && y < Chunk::sizeY && lz >= 0 && lz < Chunk::sizeZ) {
            size_t idx = idxLocal(lx,y,lz);
            size_t expected = static_cast<size_t>(Chunk::sizeX) * Chunk::sizeY * Chunk::sizeZ;
            if (it->second.size() != expected) {
                std::cerr << "Chunk::buildMeshDataFromVoxelsWithNeighbors: generated neighbor size incorrect (expected " << expected << " got " << it->second.size() << ") - treating as empty" << std::endl;
                return 0;
            }
            if (idx >= it->second.size()) {
                std::cerr << "Chunk::buildMeshDataFromVoxelsWithNeighbors: computed generated neighbor index out-of-bounds - treating as empty" << std::endl;
                return 0;
            }
            return it->second[idx];
        }
        return 0;
    };

    auto pushVertex = [&](const glm::vec3& v, uint32_t n, uint32_t a, float u, float v_coord) {
        vertices.push_back(v.x + originX);
        vertices.push_back(v.y);
        vertices.push_back(v.z + originZ);
        normals.push_back(n);
        ambient.push_back(a);
        uvs.push_back(u);
        uvs.push_back(v_coord);
    };

    // Create a lambda that wraps the sample function for AO calculations
    auto sampleForAO = [&sample](int sx, int sy, int sz) -> bool {
        return sample(sx, sy, sz) != 0;
    };

    for (int x = 0; x < sizeX; ++x) {
        for (int y = 0; y < sizeY; ++y) {
            for (int z = 0; z < sizeZ; ++z) {
                uint8_t blockId = voxels[idxLocal(x,y,z)];
                if (blockId == 0) continue;

                const BlockDef* blockDef = registry.getBlock(blockId);
                if (!blockDef) blockDef = registry.getBlock(1);

                for (int f = 0; f < 6; ++f) {
                    int sx = x + (f==0?1:(f==1?-1:0));
                    int sy = y + (f==2?1:(f==3?-1:0));
                    int sz = z + (f==4?1:(f==5?-1:0));
                    uint8_t neighbourId = sample(sx,sy,sz);
                    if (neighbourId != 0 && registry.isOpaque(neighbourId)) continue;

                    ++faceCounts[f];

                    const FaceUV& faceUV = blockDef->faceUVs[f];

                    // Calculate smooth ambient occlusion with cross-chunk support
                    auto ao = AmbientOcclusion::calculateFaceAO(x, y, z, f, sampleForAO);
                    uint32_t baseBrightness = (f==2) ? 255u : 240u;
                    auto aoToBrightness = [baseBrightness](int aoValue) -> uint32_t {
                        float factor = 0.7f + (aoValue / 3.0f) * 0.3f;
                        uint32_t brightness = static_cast<uint32_t>(baseBrightness * factor);
                        return std::max(brightness, 150u); // Never go below 150 (safety)
                    };
                    uint32_t amb0 = aoToBrightness(ao[0]);
                    uint32_t amb1 = aoToBrightness(ao[1]);
                    uint32_t amb2 = aoToBrightness(ao[2]);
                    uint32_t amb3 = aoToBrightness(ao[3]);
                    const int* q = MeshGeometry::faceIndices[f];
                    glm::vec3 v0 = MeshGeometry::cubeVertices[q[0]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v1 = MeshGeometry::cubeVertices[q[1]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v2 = MeshGeometry::cubeVertices[q[2]] + glm::vec3((float)x, (float)y, (float)z);
                    glm::vec3 v3 = MeshGeometry::cubeVertices[q[3]] + glm::vec3((float)x, (float)y, (float)z);

                    static const glm::vec3 expectedNormals[6] = {
                        glm::vec3( 1.0f,  0.0f,  0.0f),
                        glm::vec3(-1.0f,  0.0f,  0.0f),
                        glm::vec3( 0.0f,  1.0f,  0.0f),
                        glm::vec3( 0.0f, -1.0f,  0.0f),
                        glm::vec3( 0.0f,  0.0f,  1.0f),
                        glm::vec3( 0.0f,  0.0f, -1.0f)
                    };

                    glm::vec3 triNormal = glm::cross(v1 - v0, v2 - v0);
                    float d = glm::dot(triNormal, expectedNormals[f]);

                    float u0 = faceUV.uMin, v0_uv = faceUV.vMin;
                    float u1 = faceUV.uMin, v1_uv = faceUV.vMax;
                    float u2 = faceUV.uMax, v2_uv = faceUV.vMax;
                    float u3 = faceUV.uMax, v3_uv = faceUV.vMin;

                    if (d >= 0.0f) {
                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);

                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);
                    } else {
                        pushVertex(v2, f, amb2, u2, v2_uv);
                        pushVertex(v1, f, amb1, u1, v1_uv);
                        pushVertex(v0, f, amb0, u0, v0_uv);

                        pushVertex(v0, f, amb0, u0, v0_uv);
                        pushVertex(v3, f, amb3, u3, v3_uv);
                        pushVertex(v2, f, amb2, u2, v2_uv);
                    }
                }
            }
        }
    }

    if (!vertices.empty()) {
        out.vertices = std::move(vertices);
        out.normals = std::move(normals);
        out.ambient = std::move(ambient);
        out.uvs = std::move(uvs);
        out.voxels = std::move(voxels);
        for (int i=0;i<6;++i) out.faceCounts[i]=faceCounts[i];
        out.valid = true;
    } else {
        out.valid = false;
    }

    return out;
}

bool Chunk::uploadMeshData(Chunk::MeshData&& out) {
    if (!out.valid) {
        mesh.reset();
        return false;
    }

    bool voxelsChanged = false;
    // adopt voxel snapshot if present and detect changes
    if (!out.voxels.empty()) {
        if (this->voxels.size() != out.voxels.size()) {
            voxelsChanged = true;
        } else if (!this->voxels.empty()) {
            // compare contents
            voxelsChanged = (std::memcmp(this->voxels.data(), out.voxels.data(), this->voxels.size()) != 0);
        } else {
            // previous was empty but new is not
            voxelsChanged = true;
        }

        if (voxelsChanged) {
            this->voxels = std::move(out.voxels);
            // bump generation so any pending/stale jobs can be detected
            ++this->generation;
        }
    }

    mesh = std::make_unique<Mesh>(std::move(out.vertices), std::move(out.normals), std::move(out.ambient), std::move(out.uvs));

    // Store last face counts for diagnostics and seam detection
    this->lastFaceCounts = out.faceCounts;

    return voxelsChanged;
}

// Backwards-compat wrapper: runs the worker-style pipeline synchronously
void Chunk::buildMesh() {
    auto md = buildMeshData();
    uploadMeshData(std::move(md));
}
