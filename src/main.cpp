#include "game/Game.hpp"
#include "game/GameConfig.hpp"

int main(int argc, char** argv) {
    // Parse command-line configuration
    GameConfig config;
    if (!config.parseCommandLine(argc, argv)) {
        return 0; // User requested help
    }

    // Create and run the game
    Game game(config);
    game.run();

    return 0;
}
