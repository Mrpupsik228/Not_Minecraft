#include "mesh.hpp"

Mesh::Mesh(std::vector<float> vertices, std::vector<uint32_t> normals, std::vector<uint32_t> ambient, std::vector<float> uvs) {
    // Move provided data into members
    this->vertices = std::move(vertices);
    this->normals = std::move(normals);
    this->ambient = std::move(ambient);
    this->uvs = std::move(uvs);

    // compute vertex count (assume positions are 3 floats per vertex)
    if (this->vertices.size() % 3 == 0)
        vertexCount = static_cast<uint32_t>(this->vertices.size() / 3);
    else
        vertexCount = 0;

    // Create and setup VAO and buffers
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Positions
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(float), this->vertices.data(), GL_STATIC_DRAW);
    // layout location 0: vec3 position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    // Normals (if provided) - uploaded as unsigned ints, integer attribute
    if (!this->normals.empty()) {
        glGenBuffers(1, &nbo);
        glBindBuffer(GL_ARRAY_BUFFER, nbo);
        glBufferData(GL_ARRAY_BUFFER, this->normals.size() * sizeof(uint32_t), this->normals.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(1);
        // integer attribute with 1 component per vertex
        glVertexAttribIPointer(1, 1, GL_UNSIGNED_INT, 0, (void*)0);
    }

    // Ambient (if provided) - uploaded as unsigned ints, integer attribute
    if (!this->ambient.empty()) {
        glGenBuffers(1, &abo);
        glBindBuffer(GL_ARRAY_BUFFER, abo);
        glBufferData(GL_ARRAY_BUFFER, this->ambient.size() * sizeof(uint32_t), this->ambient.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(2);
        glVertexAttribIPointer(2, 1, GL_UNSIGNED_INT, 0, (void*)0);
    }

    // UVs (if provided) - texture coordinates as floats
    if (!this->uvs.empty()) {
        glGenBuffers(1, &uvo);
        glBindBuffer(GL_ARRAY_BUFFER, uvo);
        glBufferData(GL_ARRAY_BUFFER, this->uvs.size() * sizeof(float), this->uvs.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(3);
        // layout location 3: vec2 uv
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    }

    // Unbind to leave a clean state
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

Mesh::~Mesh() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (nbo) glDeleteBuffers(1, &nbo);
    if (abo) glDeleteBuffers(1, &abo);
    if (uvo) glDeleteBuffers(1, &uvo);
    if (vao) glDeleteVertexArrays(1, &vao);
}

void Mesh::render() const {
    if (vertexCount == 0) return;
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
    glBindVertexArray(0);
}

