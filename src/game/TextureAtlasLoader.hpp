#pragma once

#include <glad/glad.h>
#include <string>

class TextureAtlasLoader {
public:
    struct AtlasData {
        unsigned int textureId;
        int width;
        int height;
        bool isValid;
    };

    // Load texture atlas from file, or create procedural one if file doesn't exist
    static AtlasData loadAtlas(const std::string& filePath);

private:
    // Create a procedural fallback texture atlas
    static AtlasData createProceduralAtlas(int width, int height);

    // Setup OpenGL texture parameters for pixelated Minecraft-style look
    static void setupTextureParameters(unsigned int textureId);
};
