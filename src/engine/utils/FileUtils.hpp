#pragma once

#include <string>

class FileUtils {
public:
    // Load entire file contents into a string
    static std::string loadTextFile(const std::string& filePath);

    // Check if a file exists
    static bool fileExists(const std::string& filePath);
};
