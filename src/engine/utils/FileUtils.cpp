#include "FileUtils.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

std::string FileUtils::loadTextFile(const std::string& filePath) {
    std::ifstream file(filePath);

    if (!file) {
        std::cerr << "Failed to open file: " << filePath << std::endl;
        return std::string();
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool FileUtils::fileExists(const std::string& filePath) {
    std::ifstream file(filePath);
    return file.good();
}
