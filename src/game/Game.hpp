#pragma once

#include "GameConfig.hpp"
#include "Player.hpp"
#include "Chunk/ChunkManager.hpp"
#include "TextureAtlasLoader.hpp"
#include <engine/graphics/ShaderProgram.hpp>
#include <engine/io/window.hpp>
#include <engine/io/input.hpp>
#include <glm/glm.hpp>
#include <memory>

class Game {
public:
    explicit Game(const GameConfig& config);
    ~Game();

    // Run the main game loop
    void run();

private:
    // Initialize OpenGL state and resources
    void initializeGraphics();

    // Initialize block registry and textures
    void initializeBlocks();

    // Process input for one frame
    void processInput(float deltaTime);

    // Update game state for one frame
    void update(float deltaTime);

    // Render one frame
    void render();

    // Update projection matrix based on current window size
    void updateProjectionMatrix();

    // Print control instructions
    void printControls();

private:
    GameConfig config;

    // Core systems
    std::unique_ptr<Window> window;
    std::unique_ptr<Input> input;
    std::unique_ptr<ChunkManager> chunkManager;
    std::unique_ptr<ShaderProgram> shader;
    std::unique_ptr<Player> player;

    // Rendering resources
    TextureAtlasLoader::AtlasData atlasData;

    // Game state
    uint8_t selectedBlock;
    double lastFrameTime;

    // Fog settings
    float fogNear;
    float fogFar;
};
