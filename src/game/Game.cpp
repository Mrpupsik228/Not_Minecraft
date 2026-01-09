#include "Game.hpp"
#include "Block/BlockRegistry.hpp"
#include "Block/BlockTextureConfigurator.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

Game::Game(const GameConfig& config)
    : config(config)
    , selectedBlock(1)  // Start with stone
    , lastFrameTime(0.0)
{
    // Request MSAA with 4 samples for antialiasing
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Create window and input system
    window = std::make_unique<Window>(config.windowWidth, config.windowHeight,
                                      config.windowTitle.c_str());
    input = std::make_unique<Input>(window->getHandle());

    // Initialize graphics and resources
    initializeGraphics();
    initializeBlocks();

    // Create game systems
    chunkManager = std::make_unique<ChunkManager>(config.viewRadius, config.baseSeed);
    player = std::make_unique<Player>();
    shader = std::make_unique<ShaderProgram>("assets/shaders/world.vertex",
                                             "assets/shaders/world.fragment");

    // Calculate fog distances based on render distance
    const float renderDistance = config.viewRadius * 16.0f;
    fogNear = renderDistance * 0.6f;   // Fog starts at 60% of render distance
    fogFar = renderDistance * 0.95f;   // Fog is fully opaque at 95% of render distance

    std::cerr << "Fog: near=" << fogNear << ", far=" << fogFar << std::endl;

    // Set initial projection
    updateProjectionMatrix();

    // Print controls
    printControls();
}

Game::~Game() = default;

void Game::initializeGraphics() {
    // Setup OpenGL state
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glClearColor(0.53f, 0.81f, 0.92f, 1.0f); // Sky color
    glEnable(GL_MULTISAMPLE); // Enable MSAA antialiasing

    // Load texture atlas
    atlasData = TextureAtlasLoader::loadAtlas("assets/textures/block_atlas.png");
}

void Game::initializeBlocks() {
    // Initialize block registry with default blocks
    auto& registry = BlockRegistry::instance();
    registry.initializeDefaults();

    // Configure block textures from atlas (256x256 atlas with 16x16 tiles)
    const int atlasWidth = 256;
    const int atlasHeight = 256;
    const int tileSize = 16;

    BlockTextureConfigurator::configureBlockTextures(registry, atlasWidth,
                                                     atlasHeight, tileSize);
}

void Game::run() {
    lastFrameTime = glfwGetTime();

    while (window->isRunning()) {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;

        // Swap buffers first to display previous frame while computing next
        window->swapBuffers();

        // Update input before polling events
        input->update();
        window->pollEvents();

        // Process input, update game state, and render
        processInput(deltaTime);
        update(deltaTime);
        render();
    }
}

void Game::processInput(float deltaTime) {
    // Exit on Escape
    if (input->justPressed(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(window->getHandle(), GLFW_TRUE);
        return;
    }

    // Block selection (1-8 keys)
    if (input->justPressed(GLFW_KEY_1)) selectedBlock = 1;
    if (input->justPressed(GLFW_KEY_2)) selectedBlock = 2;
    if (input->justPressed(GLFW_KEY_3)) selectedBlock = 3;
    if (input->justPressed(GLFW_KEY_4)) selectedBlock = 4;
    if (input->justPressed(GLFW_KEY_5)) selectedBlock = 5;
    if (input->justPressed(GLFW_KEY_6)) selectedBlock = 6;
    if (input->justPressed(GLFW_KEY_7)) selectedBlock = 7;
    if (input->justPressed(GLFW_KEY_8)) selectedBlock = 8;

    // Update player from input (with physics and collision)
    player->update(*input, deltaTime, chunkManager.get());

    // Block breaking and placing (raycast from eye position)
    glm::ivec3 hitPos, placePos;
    if (chunkManager->raycast(player->getEyePosition(), player->getForward(),
                             10.0f, hitPos, placePos)) {
        // Left click to break block
        if (input->justMousePressed(GLFW_MOUSE_BUTTON_LEFT)) {
            chunkManager->setBlock(hitPos.x, hitPos.y, hitPos.z, 0); // 0 = air
        }
        // Middle click to place block (right is used for camera)
        if (input->justMousePressed(GLFW_MOUSE_BUTTON_MIDDLE)) {
            chunkManager->setBlock(placePos.x, placePos.y, placePos.z, selectedBlock);
        }
    }
}

void Game::update(float deltaTime) {
    // Update chunks around the player position
    chunkManager->update(player->getPosition());
}

void Game::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Setup camera/view matrix
    glm::vec3 cameraPosition = player->getEyePosition();
    glm::vec3 cameraTarget = cameraPosition + player->getForward();
    glm::mat4 viewMatrix = glm::lookAt(cameraPosition, cameraTarget,
                                       glm::vec3(0.0f, 1.0f, 0.0f));

    // Update projection in case window resized
    updateProjectionMatrix();

    // Setup shader uniforms
    shader->use();
    shader->setMat4("view", viewMatrix);
    shader->setFloat("fogNear", fogNear);
    shader->setFloat("fogFar", fogFar);

    // Bind texture atlas
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlasData.textureId);
    shader->setInt("blockAtlas", 0);

    // Render all chunks
    chunkManager->render();
}

void Game::updateProjectionMatrix() {
    glm::uvec2 windowSize = window->getSize();
    float aspectRatio = 1.0f;

    if (windowSize.y != 0) {
        aspectRatio = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);
    }

    glm::mat4 projectionMatrix = glm::perspective(glm::radians(60.0f),
                                                  aspectRatio, 0.1f, 1000.0f);

    shader->use();
    shader->setMat4("projection", projectionMatrix);
}

void Game::printControls() {
    printf("Controls:\n");
    printf("  WASD: Move, Space: Jump/Ascend, Left Ctrl: Descend (fly mode)\n");
    printf("  Right Mouse: Look, Shift: Sprint, F: Toggle fly mode\n");
    printf("  Left Click: Break block, Middle Click: Place block\n");
    printf("  1-8: Select block type, Esc: Quit\n");
}
