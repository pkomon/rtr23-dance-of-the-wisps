#pragma once
#include "config.h"

namespace vkUtil {
    std::vector<char> readFile(std::string filename, bool debug) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (debug) {
            std::cout << "Failed to load \"" << filename << "\"" << std::endl;
        }

        size_t fileSize{static_cast<size_t>(file.tellg())};
        std::vector<char> buffer{fileSize};
        file.seekg(0);
        file.read(buffer.data(), fileSize);
        file.close();

        return buffer;
    }
}