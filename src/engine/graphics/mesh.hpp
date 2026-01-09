#pragma once

#include <glad/glad.h>
#include <cstdint>
#include <vector>

class Mesh {
public:
    Mesh(std::vector<float> vertices, std::vector<uint32_t> normals, std::vector<uint32_t> ambient, std::vector<float> uvs = {});
    ~Mesh();

    void render() const;
private:
    // OpenGL objects
    GLuint vao{0}; // vertex array object
    GLuint vbo{0}; // vertex buffer (positions)
    GLuint nbo{0}; // normals buffer (integer-packed)
    GLuint abo{0}; // ambient buffer (integer-packed)
    GLuint uvo{0}; // UV buffer (texture coordinates)

    // number of vertices (not number of floats)
    std::uint32_t vertexCount{0};

    // CPU-side copies of the supplied data
    std::vector<float> vertices;
    std::vector<uint32_t> normals;
    std::vector<uint32_t> ambient;
    std::vector<float> uvs;
};
