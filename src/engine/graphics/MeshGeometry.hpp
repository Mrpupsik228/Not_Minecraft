#pragma once

#include <glm/vec3.hpp>

// Geometry constants for cube mesh generation
namespace MeshGeometry {
    // 8 vertices of a unit cube (0,0,0) to (1,1,1)
    extern const glm::vec3 cubeVertices[8];

    // Face vertex indices (each face is a quad with 4 vertex indices)
    // Faces: +X, -X, +Y, -Y, +Z, -Z
    // Vertices ordered CCW when viewed from outside
    extern const int faceIndices[6][4];

    // Normal vectors for each face direction
    extern const glm::vec3 faceNormals[6];
}
