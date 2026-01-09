#include "MeshGeometry.hpp"

namespace MeshGeometry {
    // 8 vertices of a unit cube
    // Ordering: z=0 plane first, then z=1 plane
    const glm::vec3 cubeVertices[8] = {
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0}, // z=0 plane (indices 0-3)
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}  // z=1 plane (indices 4-7)
    };

    // Face vertex indices (quad ordering: v0,v1,v2,v3)
    // Ordered CCW when viewed from outside
    const int faceIndices[6][4] = {
        {1,2,6,5}, // +X (right face)
        {0,4,7,3}, // -X (left face)
        {2,3,7,6}, // +Y (top face)
        {0,1,5,4}, // -Y (bottom face)
        {4,5,6,7}, // +Z (front face)
        {1,2,3,0}  // -Z (back face)
    };

    // Normal vectors for each face direction
    const glm::vec3 faceNormals[6] = {
        { 1.0f,  0.0f,  0.0f}, // +X
        {-1.0f,  0.0f,  0.0f}, // -X
        { 0.0f,  1.0f,  0.0f}, // +Y
        { 0.0f, -1.0f,  0.0f}, // -Y
        { 0.0f,  0.0f,  1.0f}, // +Z
        { 0.0f,  0.0f, -1.0f}  // -Z
    };
}
