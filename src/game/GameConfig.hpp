#pragma once

#include <string>

struct GameConfig {
    int viewRadius;
    int baseSeed;
    int windowWidth;
    int windowHeight;
    std::string windowTitle;

    // Default configuration
    GameConfig()
        : viewRadius(6)
        , baseSeed(1337)
        , windowWidth(1920)
        , windowHeight(1080)
        , windowTitle("Not Minecraft") {}

    // Parse command-line arguments and update config
    bool parseCommandLine(int argc, char** argv);

    // Print help message
    static void printHelp(const char* programName);
};
