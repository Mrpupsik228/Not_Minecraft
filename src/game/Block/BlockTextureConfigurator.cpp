#include "BlockTextureConfigurator.hpp"
#include <iostream>

void BlockTextureConfigurator::configureBlockTextures(BlockRegistry& registry,
                                                      int atlasWidth,
                                                      int atlasHeight,
                                                      int tileSize) {
    // Stone - tile (0, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("stone"),
                                  atlasWidth, atlasHeight, 0, 0, tileSize);

    // Grass - different textures for top/bottom/sides
    uint8_t grass = registry.getBlockId("grass");
    configureMultiFaceBlock(registry, grass, atlasWidth, atlasHeight, tileSize,
                           1, 0,  // top = grass top
                           2, 0,  // bottom = dirt
                           3, 0); // sides = grass side

    // Dirt - tile (2, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("dirt"),
                                  atlasWidth, atlasHeight, 2, 0, tileSize);

    // Cobblestone - tile (9, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("cobblestone"),
                                  atlasWidth, atlasHeight, 9, 0, tileSize);

    // Planks - tile (4, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("planks"),
                                  atlasWidth, atlasHeight, 4, 0, tileSize);

    // Log - different textures for top/bottom and sides
    uint8_t log = registry.getBlockId("log");
    configureMultiFaceBlock(registry, log, atlasWidth, atlasHeight, tileSize,
                           5, 0,  // top = log rings
                           5, 0,  // bottom = log rings
                           6, 0); // sides = bark

    // Glass - tile (7, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("glass"),
                                  atlasWidth, atlasHeight, 7, 0, tileSize);

    // Leaves - tile (8, 0)
    registry.setAllFacesFromAtlas(registry.getBlockId("leaves"),
                                  atlasWidth, atlasHeight, 8, 0, tileSize);

    std::cout << "BlockRegistry initialized with texture coordinates" << std::endl;
}

void BlockTextureConfigurator::configureMultiFaceBlock(BlockRegistry& registry,
                                                       uint8_t blockId,
                                                       int atlasWidth,
                                                       int atlasHeight,
                                                       int tileSize,
                                                       int topTileX, int topTileY,
                                                       int bottomTileX, int bottomTileY,
                                                       int sideTileX, int sideTileY) {
    // Top face (+Y)
    registry.setFaceUVFromAtlas(blockId, 2, atlasWidth, atlasHeight,
                               topTileX, topTileY, tileSize);

    // Bottom face (-Y)
    registry.setFaceUVFromAtlas(blockId, 3, atlasWidth, atlasHeight,
                               bottomTileX, bottomTileY, tileSize);

    // Side faces (+X, -X, +Z, -Z)
    for (int face : {0, 1, 4, 5}) {
        registry.setFaceUVFromAtlas(blockId, face, atlasWidth, atlasHeight,
                                   sideTileX, sideTileY, tileSize);
    }
}
