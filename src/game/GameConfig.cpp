#include "GameConfig.hpp"
#include <iostream>
#include <algorithm>

bool GameConfig::parseCommandLine(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);

        if (arg == "--view-radius" || arg == "-r") {
            if (i + 1 < argc) {
                try {
                    viewRadius = std::max(0, std::stoi(argv[++i]));
                } catch (...) {
                    std::cerr << "Invalid view radius value; using default "
                              << viewRadius << "\n";
                }
            }
        } else if (arg == "--seed" || arg == "-s") {
            if (i + 1 < argc) {
                try {
                    baseSeed = std::stoi(argv[++i]);
                } catch (...) {
                    std::cerr << "Invalid seed value; using default "
                              << baseSeed << "\n";
                }
            }
        } else if (arg == "--help" || arg == "-h") {
            printHelp(argv[0]);
            return false;
        }
    }

    std::cerr << "Using view radius = " << viewRadius << " chunks" << std::endl;
    std::cerr << "Using seed = " << baseSeed << std::endl;

    return true;
}

void GameConfig::printHelp(const char* programName) {
    std::cout << "Usage: " << programName << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --view-radius, -r <N>  Set view/render radius in chunks (default: 6)" << std::endl;
    std::cout << "  --seed, -s <N>         Set world generation seed (default: 1337)" << std::endl;
    std::cout << "  --help, -h             Show this help message" << std::endl;
}
