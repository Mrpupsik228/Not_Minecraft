#pragma once

#include "AmbientOcclusion.hpp"
#include <engine/graphics/MeshGeometry.hpp>
#include "../Block/BlockRegistry.hpp"
#include <glm/vec3.hpp>
#include <glm/geometric.hpp>
#include <vector>
#include <cstdint>
#include <array>
#include <algorithm>

// Utility class for building voxel meshes from block data
class MeshBuilder {
public:
    // Mesh data structure (matches Chunk::MeshData for now, will be consolidated)
    struct MeshData {
        std::vector<float> vertices;
        std::vector<uint32_t> normals;
        std::vector<uint32_t> ambient;  // Fixed typo: was "ambiant"
        std::vector<float> uvs;
        int originX{0};
        int originZ{0};
        bool valid{false};
        std::vector<uint8_t> voxels;  // Optional voxel snapshot
        std::array<int,6> faceCounts{};
    };

    // Build mesh from voxel data using a custom sampling function
    // sampleFunc: function(int x, int y, int z) -> bool, returns true if block is solid
    // sizeX, sizeY, sizeZ: dimensions of the voxel grid
    template<typename SampleFunc, typename GetBlockFunc>
    static MeshData buildMesh(
        int originX,
        int originZ,
        SampleFunc sampleFunc,
        GetBlockFunc getBlockFunc,
        int sizeX,
        int sizeY,
        int sizeZ
    ) {
        MeshData out;
        out.originX = originX;
        out.originZ = originZ;

        std::vector<float> vertices;
        std::vector<uint32_t> normals;
        std::vector<uint32_t> ambient;
        std::vector<float> uvs;

        int faceCounts[6] = {0,0,0,0,0,0};

        auto& registry = BlockRegistry::instance();

        // Helper to push a vertex with all its attributes
        auto pushVertex = [&](const glm::vec3& v, uint32_t n, uint32_t a, float u, float vCoord) {
            vertices.push_back(v.x + originX);
            vertices.push_back(v.y);
            vertices.push_back(v.z + originZ);
            normals.push_back(n);
            ambient.push_back(a);
            uvs.push_back(u);
            uvs.push_back(vCoord);
        };

        // Iterate through all voxel positions
        for (int x = 0; x < sizeX; ++x) {
            for (int y = 0; y < sizeY; ++y) {
                for (int z = 0; z < sizeZ; ++z) {
                    uint8_t blockId = getBlockFunc(x, y, z);
                    if (blockId == 0) continue; // Air block

                    // Get block definition for UV coordinates
                    const BlockDef* blockDef = registry.getBlock(blockId);
                    if (!blockDef) blockDef = registry.getBlock(1); // Fallback to stone

                    // For each of 6 faces, check if neighbor is transparent
                    for (int f = 0; f < 6; ++f) {
                        int nx = x + (f==0?1:(f==1?-1:0));
                        int ny = y + (f==2?1:(f==3?-1:0));
                        int nz = z + (f==4?1:(f==5?-1:0));

                        // Check neighbor - if it's solid and opaque, skip this face
                        uint8_t neighbourId = getBlockFunc(nx, ny, nz);
                        if (neighbourId != 0 && registry.isOpaque(neighbourId)) continue;

                        // Increment face counter for diagnostics
                        ++faceCounts[f];

                        // Get UV coordinates for this face
                        const FaceUV& faceUV = blockDef->faceUVs[f];

                        // Calculate smooth ambient occlusion for each vertex
                        auto ao = AmbientOcclusion::calculateFaceAO(x, y, z, f, sampleFunc);

                        // Base brightness for this face (top faces are naturally brighter)
                        uint32_t baseBrightness = (f==2) ? 255u : 240u;

                        // Map AO values (0-3) to brightness multipliers
                        auto aoToBrightness = [baseBrightness](int aoValue) -> uint32_t {
                            float factor = 0.7f + (aoValue / 3.0f) * 0.3f;
                            uint32_t brightness = static_cast<uint32_t>(baseBrightness * factor);
                            return std::max(brightness, 150u); // Never go below 150
                        };

                        uint32_t amb0 = aoToBrightness(ao[0]);
                        uint32_t amb1 = aoToBrightness(ao[1]);
                        uint32_t amb2 = aoToBrightness(ao[2]);
                        uint32_t amb3 = aoToBrightness(ao[3]);

                        // Get quad vertices from face indices
                        const int* q = MeshGeometry::faceIndices[f];
                        glm::vec3 v0 = MeshGeometry::cubeVertices[q[0]] + glm::vec3((float)x, (float)y, (float)z);
                        glm::vec3 v1 = MeshGeometry::cubeVertices[q[1]] + glm::vec3((float)x, (float)y, (float)z);
                        glm::vec3 v2 = MeshGeometry::cubeVertices[q[2]] + glm::vec3((float)x, (float)y, (float)z);
                        glm::vec3 v3 = MeshGeometry::cubeVertices[q[3]] + glm::vec3((float)x, (float)y, (float)z);

                        // Compute triangle normal to check winding order
                        glm::vec3 triNormal = glm::cross(v1 - v0, v2 - v0);
                        float d = glm::dot(triNormal, MeshGeometry::faceNormals[f]);

                        // UV coordinates for the quad corners
                        float u0 = faceUV.uMin, v0Uv = faceUV.vMin;
                        float u1 = faceUV.uMin, v1Uv = faceUV.vMax;
                        float u2 = faceUV.uMax, v2Uv = faceUV.vMax;
                        float u3 = faceUV.uMax, v3Uv = faceUV.vMin;

                        if (d >= 0.0f) {
                            // Normal points outward -> use standard winding
                            pushVertex(v0, f, amb0, u0, v0Uv);
                            pushVertex(v1, f, amb1, u1, v1Uv);
                            pushVertex(v2, f, amb2, u2, v2Uv);

                            pushVertex(v2, f, amb2, u2, v2Uv);
                            pushVertex(v3, f, amb3, u3, v3Uv);
                            pushVertex(v0, f, amb0, u0, v0Uv);
                        } else {
                            // Winding is reversed; flip triangle order
                            pushVertex(v2, f, amb2, u2, v2Uv);
                            pushVertex(v1, f, amb1, u1, v1Uv);
                            pushVertex(v0, f, amb0, u0, v0Uv);

                            pushVertex(v0, f, amb0, u0, v0Uv);
                            pushVertex(v3, f, amb3, u3, v3Uv);
                            pushVertex(v2, f, amb2, u2, v2Uv);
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
            for (int i=0; i<6; ++i) out.faceCounts[i] = faceCounts[i];
            out.valid = true;
        } else {
            out.valid = false;
        }

        return out;
    }
};
