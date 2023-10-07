#pragma once
#include "config.h"

namespace vkUtil {
    std::vector<char> readFile(std::string fileName, bool debug) {
        std::ifstream file(fileName, std::ios::ate | std::ios::binary);

        if (debug && !file.is_open()) {
            std::cout << "Failed to load \"" << fileName << "\"" << std::endl;
        }

        size_t fileSize{static_cast<size_t>(file.tellg())};
        std::vector<char> buffer(fileSize);
        file.seekg(0);
        file.read(buffer.data(), fileSize);
        file.close();

        return buffer;
    }

    vk::ShaderModule createModule(std::string fileName, vk::Device device,
                                  bool debug) {
        std::vector<char> sourceCode = readFile(fileName, debug);
        vk::ShaderModuleCreateInfo moduleInfo = {};
        moduleInfo.flags = vk::ShaderModuleCreateFlagBits();
        moduleInfo.codeSize = sourceCode.size();
        moduleInfo.pCode =
            reinterpret_cast<const uint32_t *>(sourceCode.data());

        try {
            return device.createShaderModule(moduleInfo);
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create shader module for \"" << fileName
                          << "\"" << std::endl;
            }
        }

        return nullptr;
    }
}