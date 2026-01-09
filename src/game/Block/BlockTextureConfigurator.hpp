#pragma once

#include "BlockRegistry.hpp"

class BlockTextureConfigurator {
public:
    // Configure all block textures from the atlas
    static void configureBlockTextures(BlockRegistry& registry, int atlasWidth, int atlasHeight, int tileSize);

private:
    // Helper to configure a block with different textures for different faces
    static void configureMultiFaceBlock(BlockRegistry& registry, uint8_t blockId,
                                       int atlasWidth, int atlasHeight, int tileSize,
                                       int topTileX, int topTileY,
                                       int bottomTileX, int bottomTileY,
                                       int sideTileX, int sideTileY);
};
