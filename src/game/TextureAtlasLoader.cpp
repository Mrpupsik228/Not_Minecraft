#include "TextureAtlasLoader.hpp"
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "../../external/stb_image.h"

TextureAtlasLoader::AtlasData TextureAtlasLoader::loadAtlas(const std::string& filePath) {
    AtlasData result{0, 0, 0, false};

    // Generate texture object
    glGenTextures(1, &result.textureId);
    glBindTexture(GL_TEXTURE_2D, result.textureId);

    int channels;
    unsigned char* textureData = nullptr;

    // Try to load texture atlas from file
    stbi_set_flip_vertically_on_load(false); // Don't flip for OpenGL
    textureData = stbi_load(filePath.c_str(), &result.width, &result.height, &channels, 4); // Force RGBA

    if (textureData) {
        std::cout << "Loaded texture atlas: " << filePath
                  << " (" << result.width << "x" << result.height
                  << ", " << channels << " channels)" << std::endl;

        // Upload texture to GPU
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, result.width, result.height,
                     0, GL_RGBA, GL_UNSIGNED_BYTE, textureData);

        result.isValid = true;
        stbi_image_free(textureData);
    } else {
        // Fallback: create a procedural texture atlas
        std::cout << "Could not load " << filePath
                  << ", creating procedural texture atlas" << std::endl;

        AtlasData proceduralAtlas = createProceduralAtlas(256, 256);
        result.width = proceduralAtlas.width;
        result.height = proceduralAtlas.height;
        result.isValid = true;
    }

    setupTextureParameters(result.textureId);

    std::cout << "Texture atlas ready: " << result.width << "x" << result.height << std::endl;

    return result;
}

TextureAtlasLoader::AtlasData TextureAtlasLoader::createProceduralAtlas(int width, int height) {
    AtlasData result{0, width, height, true};

    unsigned char* textureData = new unsigned char[width * height * 4];

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 4;

            // Determine which 16x16 tile we're in
            int tileX = x / 16;
            int tileY = y / 16;

            // Create different colors for different tiles
            unsigned char r = 128 + (tileX * 23) % 128;
            unsigned char g = 128 + (tileY * 37) % 128;
            unsigned char b = 128 + ((tileX + tileY) * 17) % 128;

            // Add some noise/pattern within each tile
            int localX = x % 16;
            int localY = y % 16;
            bool edge = (localX == 0 || localX == 15 || localY == 0 || localY == 15);

            if (edge) {
                r = r * 0.7f;
                g = g * 0.7f;
                b = b * 0.7f;
            }

            textureData[idx + 0] = r;
            textureData[idx + 1] = g;
            textureData[idx + 2] = b;
            textureData[idx + 3] = 255;
        }
    }

    // Upload texture to GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, textureData);

    delete[] textureData;

    return result;
}

void TextureAtlasLoader::setupTextureParameters(unsigned int textureId) {
    glBindTexture(GL_TEXTURE_2D, textureId);

    // Set texture parameters for pixelated Minecraft-style look
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenerateMipmap(GL_TEXTURE_2D);
}
