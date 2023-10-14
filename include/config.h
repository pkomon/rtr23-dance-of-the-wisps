#pragma once

#include <vulkan/vulkan.hpp>
#include <glfw/glfw3.h>
#include <iostream>
#include <vector>
#include <set>
#include <string>
#include <optional>
#include <filesystem>
#include <fstream>
#include <unordered_map>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include <thread>
#include <mutex>

struct BufferInput {
    size_t size;
    vk::BufferUsageFlags usage;
    vk::Device logicalDevice;
    vk::PhysicalDevice physicalDevice;
    vk::MemoryPropertyFlags memoryProperties;
};

struct Buffer {
    vk::Buffer vkBuffer;
    vk::DeviceMemory bufferMemory;
};

enum class PipelineTypes {
    RAYTRACE,
};

std::vector<std::string> split(std::string line, std::string delimiter);
