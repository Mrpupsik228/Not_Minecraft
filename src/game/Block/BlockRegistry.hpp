#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>

// UV coordinates for a single face (min and max coords in texture atlas)
struct FaceUV {
    float uMin, vMin;  // Bottom-left corner
    float uMax, vMax;  // Top-right corner

    FaceUV() : uMin(0), vMin(0), uMax(1), vMax(1) {}
    FaceUV(float u0, float v0, float u1, float v1)
        : uMin(u0), vMin(v0), uMax(u1), vMax(v1) {}
};

// Block definition with UV coordinates for each face
struct BlockDef {
    uint8_t id;
    std::string name;

    // UV coordinates for each face: +X, -X, +Y, -Y, +Z, -Z
    FaceUV faceUVs[6];

    // Rendering properties
    bool isOpaque;       // Does it block light/visibility?
    bool isTransparent;  // Is it see-through (glass, water, etc)?

    BlockDef()
        : id(0), name("air"), isOpaque(false), isTransparent(true) {}
};

class BlockRegistry {
public:
    // Get the singleton instance
    static BlockRegistry& instance();

    // Initialize with default blocks (air, stone, grass, etc.)
    void initializeDefaults();

    // Register a new block type
    // Returns the assigned block ID
    uint8_t registerBlock(const std::string& name, bool isOpaque = true, bool isTransparent = false);

    // Set UV coordinates for a specific face of a block
    // face: 0=+X, 1=-X, 2=+Y, 3=-Y, 4=+Z, 5=-Z
    void setFaceUV(uint8_t blockId, int face, float uMin, float vMin, float uMax, float vMax);

    // Set UV coordinates for a specific face using atlas coordinates
    // atlasWidth/Height: size of texture atlas in pixels
    // x, y: position in atlas (in blocks)
    // face: which face to set
    void setFaceUVFromAtlas(uint8_t blockId, int face, int atlasWidth, int atlasHeight, int x, int y, int tileSize = 16);

    // Set same UV for all faces (cubic block with same texture on all sides)
    void setAllFaces(uint8_t blockId, float uMin, float vMin, float uMax, float vMax);

    // Set all faces using atlas coordinates
    void setAllFacesFromAtlas(uint8_t blockId, int atlasWidth, int atlasHeight, int x, int y, int tileSize = 16);

    // Set different UVs for top, bottom, and sides
    void setTopBottomSides(uint8_t blockId,
                           float topU0, float topV0, float topU1, float topV1,
                           float bottomU0, float bottomV0, float bottomU1, float bottomV1,
                           float sideU0, float sideV0, float sideU1, float sideV1);

    // Get block definition by ID
    const BlockDef* getBlock(uint8_t id) const;

    // Get block ID by name
    uint8_t getBlockId(const std::string& name) const;

    // Check if block is opaque (blocks visibility)
    bool isOpaque(uint8_t id) const;

    // Check if block is transparent
    bool isTransparent(uint8_t id) const;

private:
    BlockRegistry();  // Private constructor for singleton
    ~BlockRegistry() = default;

    // Disable copy
    BlockRegistry(const BlockRegistry&) = delete;
    BlockRegistry& operator=(const BlockRegistry&) = delete;

    std::vector<BlockDef> blocks;
    std::unordered_map<std::string, uint8_t> nameToId;
    uint8_t nextId;
};
