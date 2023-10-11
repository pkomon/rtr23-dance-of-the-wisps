#pragma once
#include "config.h"

namespace vkUtil {
    std::vector<char> readFile(std::string fileName);
    vk::ShaderModule createModule(std::string fileName, vk::Device device);
}