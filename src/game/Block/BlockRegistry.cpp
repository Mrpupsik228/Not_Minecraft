#include "BlockRegistry.hpp"
#include <iostream>

BlockRegistry& BlockRegistry::instance() {
    static BlockRegistry instance;
    return instance;
}

BlockRegistry::BlockRegistry() : nextId(0) {
    // Reserve space for common blocks
    blocks.reserve(256);
}

void BlockRegistry::initializeDefaults() {
    // Block 0: Air (always transparent, never rendered)
    uint8_t air = registerBlock("air", false, true);

    // Block 1: Stone
    uint8_t stone = registerBlock("stone", true, false);
    // Default UVs will be set externally or you can set them here
    // Example: setAllFaces(stone, 0.0f, 0.0f, 0.0625f, 0.0625f);

    // Block 2: Grass
    uint8_t grass = registerBlock("grass", true, false);

    // Block 3: Dirt
    uint8_t dirt = registerBlock("dirt", true, false);

    // Block 4: Cobblestone
    uint8_t cobblestone = registerBlock("cobblestone", true, false);

    // Block 5: Wood planks
    uint8_t planks = registerBlock("planks", true, false);

    // Block 6: Log
    uint8_t log = registerBlock("log", true, false);

    // Block 7: Glass
    uint8_t glass = registerBlock("glass", false, true);

    // Block 8: Leaves
    uint8_t leaves = registerBlock("leaves", false, true);

    std::cout << "BlockRegistry: initialized with " << blocks.size() << " default blocks" << std::endl;
}

uint8_t BlockRegistry::registerBlock(const std::string& name, bool isOpaque, bool isTransparent) {
    if (nextId >= 255) {
        std::cerr << "BlockRegistry: cannot register more than 255 blocks!" << std::endl;
        return 0;
    }

    // Check if block already exists
    auto it = nameToId.find(name);
    if (it != nameToId.end()) {
        std::cerr << "BlockRegistry: block '" << name << "' already registered with ID " << (int)it->second << std::endl;
        return it->second;
    }

    BlockDef block;
    block.id = nextId;
    block.name = name;
    block.isOpaque = isOpaque;
    block.isTransparent = isTransparent;

    // Initialize with default UVs (full texture)
    for (int i = 0; i < 6; ++i) {
        block.faceUVs[i] = FaceUV(0.0f, 0.0f, 1.0f, 1.0f);
    }

    blocks.push_back(block);
    nameToId[name] = nextId;

    std::cout << "BlockRegistry: registered '" << name << "' as ID " << (int)nextId << std::endl;

    return nextId++;
}

void BlockRegistry::setFaceUV(uint8_t blockId, int face, float uMin, float vMin, float uMax, float vMax) {
    if (blockId >= blocks.size()) {
        std::cerr << "BlockRegistry: invalid block ID " << (int)blockId << std::endl;
        return;
    }
    if (face < 0 || face >= 6) {
        std::cerr << "BlockRegistry: invalid face index " << face << std::endl;
        return;
    }

    blocks[blockId].faceUVs[face] = FaceUV(uMin, vMin, uMax, vMax);
}

void BlockRegistry::setFaceUVFromAtlas(uint8_t blockId, int face, int atlasWidth, int atlasHeight, int x, int y, int tileSize) {
    float uMin = static_cast<float>(x * tileSize) / atlasWidth;
    float vMin = static_cast<float>(y * tileSize) / atlasHeight;
    float uMax = static_cast<float>((x + 1) * tileSize) / atlasWidth;
    float vMax = static_cast<float>((y + 1) * tileSize) / atlasHeight;

    setFaceUV(blockId, face, uMin, vMin, uMax, vMax);
}

void BlockRegistry::setAllFaces(uint8_t blockId, float uMin, float vMin, float uMax, float vMax) {
    for (int face = 0; face < 6; ++face) {
        setFaceUV(blockId, face, uMin, vMin, uMax, vMax);
    }
}

void BlockRegistry::setAllFacesFromAtlas(uint8_t blockId, int atlasWidth, int atlasHeight, int x, int y, int tileSize) {
    for (int face = 0; face < 6; ++face) {
        setFaceUVFromAtlas(blockId, face, atlasWidth, atlasHeight, x, y, tileSize);
    }
}

void BlockRegistry::setTopBottomSides(uint8_t blockId,
                                       float topU0, float topV0, float topU1, float topV1,
                                       float bottomU0, float bottomV0, float bottomU1, float bottomV1,
                                       float sideU0, float sideV0, float sideU1, float sideV1) {
    // +Y is top (face 2), -Y is bottom (face 3)
    setFaceUV(blockId, 2, topU0, topV0, topU1, topV1);
    setFaceUV(blockId, 3, bottomU0, bottomV0, bottomU1, bottomV1);

    // All other faces are sides
    setFaceUV(blockId, 0, sideU0, sideV0, sideU1, sideV1); // +X
    setFaceUV(blockId, 1, sideU0, sideV0, sideU1, sideV1); // -X
    setFaceUV(blockId, 4, sideU0, sideV0, sideU1, sideV1); // +Z
    setFaceUV(blockId, 5, sideU0, sideV0, sideU1, sideV1); // -Z
}

const BlockDef* BlockRegistry::getBlock(uint8_t id) const {
    if (id >= blocks.size()) {
        return nullptr;
    }
    return &blocks[id];
}

uint8_t BlockRegistry::getBlockId(const std::string& name) const {
    auto it = nameToId.find(name);
    if (it != nameToId.end()) {
        return it->second;
    }
    return 0; // Return air if not found
}

bool BlockRegistry::isOpaque(uint8_t id) const {
    const BlockDef* block = getBlock(id);
    return block ? block->isOpaque : false;
}

bool BlockRegistry::isTransparent(uint8_t id) const {
    const BlockDef* block = getBlock(id);
    return block ? block->isTransparent : true;
}
