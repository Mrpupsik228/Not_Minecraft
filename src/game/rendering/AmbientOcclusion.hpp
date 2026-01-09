#pragma once

#include <array>

// Ambient occlusion calculation utilities for voxel mesh generation
namespace AmbientOcclusion {
    // Calculate ambient occlusion value for a single vertex
    // side1, side2: boolean indicating if the two edge neighbors are solid
    // corner: boolean indicating if the diagonal corner neighbor is solid
    // Returns AO value from 0 (darkest, fully occluded) to 3 (brightest, fully open)
    inline int calculateVertexAO(bool side1, bool side2, bool corner) {
        if (side1 && side2) {
            return 0; // Darkest - both sides blocked
        }
        return 3 - (int(side1) + int(side2) + int(corner));
    }

    // Calculate ambient occlusion values for all 4 vertices of a face
    // x, y, z: position of the block in chunk space
    // face: face index (0=+X, 1=-X, 2=+Y, 3=-Y, 4=+Z, 5=-Z)
    // sample: function that returns true if block at (x,y,z) is solid
    // Returns array of 4 AO values (0-3) for vertices v0, v1, v2, v3
    template<typename SampleFunc>
    std::array<int,4> calculateFaceAO(int x, int y, int z, int face, SampleFunc sample) {
        std::array<int,4> ao;

        switch(face) {
            case 0: { // +X face (right)
                ao[0] = calculateVertexAO(sample(x+1,y-1,z), sample(x+1,y,z-1), sample(x+1,y-1,z-1));
                ao[1] = calculateVertexAO(sample(x+1,y+1,z), sample(x+1,y,z-1), sample(x+1,y+1,z-1));
                ao[2] = calculateVertexAO(sample(x+1,y+1,z), sample(x+1,y,z+1), sample(x+1,y+1,z+1));
                ao[3] = calculateVertexAO(sample(x+1,y-1,z), sample(x+1,y,z+1), sample(x+1,y-1,z+1));
                break;
            }
            case 1: { // -X face (left)
                ao[0] = calculateVertexAO(sample(x-1,y-1,z), sample(x-1,y,z+1), sample(x-1,y-1,z+1));
                ao[1] = calculateVertexAO(sample(x-1,y-1,z), sample(x-1,y,z-1), sample(x-1,y-1,z-1));
                ao[2] = calculateVertexAO(sample(x-1,y+1,z), sample(x-1,y,z-1), sample(x-1,y+1,z-1));
                ao[3] = calculateVertexAO(sample(x-1,y+1,z), sample(x-1,y,z+1), sample(x-1,y+1,z+1));
                break;
            }
            case 2: { // +Y face (top)
                ao[0] = calculateVertexAO(sample(x,y+1,z-1), sample(x+1,y+1,z), sample(x+1,y+1,z-1));
                ao[1] = calculateVertexAO(sample(x,y+1,z-1), sample(x-1,y+1,z), sample(x-1,y+1,z-1));
                ao[2] = calculateVertexAO(sample(x,y+1,z+1), sample(x-1,y+1,z), sample(x-1,y+1,z+1));
                ao[3] = calculateVertexAO(sample(x,y+1,z+1), sample(x+1,y+1,z), sample(x+1,y+1,z+1));
                break;
            }
            case 3: { // -Y face (bottom)
                ao[0] = calculateVertexAO(sample(x,y-1,z-1), sample(x-1,y-1,z), sample(x-1,y-1,z-1));
                ao[1] = calculateVertexAO(sample(x,y-1,z-1), sample(x+1,y-1,z), sample(x+1,y-1,z-1));
                ao[2] = calculateVertexAO(sample(x,y-1,z+1), sample(x+1,y-1,z), sample(x+1,y-1,z+1));
                ao[3] = calculateVertexAO(sample(x,y-1,z+1), sample(x-1,y-1,z), sample(x-1,y-1,z+1));
                break;
            }
            case 4: { // +Z face (front)
                ao[0] = calculateVertexAO(sample(x-1,y,z+1), sample(x,y-1,z+1), sample(x-1,y-1,z+1));
                ao[1] = calculateVertexAO(sample(x+1,y,z+1), sample(x,y-1,z+1), sample(x+1,y-1,z+1));
                ao[2] = calculateVertexAO(sample(x+1,y,z+1), sample(x,y+1,z+1), sample(x+1,y+1,z+1));
                ao[3] = calculateVertexAO(sample(x-1,y,z+1), sample(x,y+1,z+1), sample(x-1,y+1,z+1));
                break;
            }
            case 5: { // -Z face (back)
                ao[0] = calculateVertexAO(sample(x+1,y,z-1), sample(x,y-1,z-1), sample(x+1,y-1,z-1));
                ao[1] = calculateVertexAO(sample(x+1,y,z-1), sample(x,y+1,z-1), sample(x+1,y+1,z-1));
                ao[2] = calculateVertexAO(sample(x-1,y,z-1), sample(x,y+1,z-1), sample(x-1,y+1,z-1));
                ao[3] = calculateVertexAO(sample(x-1,y,z-1), sample(x,y-1,z-1), sample(x-1,y-1,z-1));
                break;
            }
        }

        return ao;
    }

    // Convert AO value (0-3) to brightness multiplier (0-255)
    // Lower AO values result in darker vertices
    inline uint32_t aoToBrightness(int aoValue, uint32_t baseBrightness = 255) {
        // Map AO values: 0->60%, 1->75%, 2->90%, 3->100%
        constexpr float aoMultipliers[4] = {0.6f, 0.75f, 0.9f, 1.0f};
        return static_cast<uint32_t>(baseBrightness * aoMultipliers[aoValue]);
    }
}
