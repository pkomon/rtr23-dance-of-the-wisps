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

/**
 * @brief Supported Mesh types. See also VertexMenagerie to see how mesh data is
 * passed to vertex buffers.
 * TODO: This will be refactored accordingly. This hard coding is ridicolous.
 * Done for the sake of tutorial.
 */
enum class MeshTypes {
    GROUND,
    GIRL,
    SKULL
};

enum class PipelineTypes {
    SCREEN,
    RAYTRACE,
};

std::vector<std::string> split(std::string line, std::string delimiter);
