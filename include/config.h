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
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <unordered_map>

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
 */
enum class MeshTypes {
    TRIANGLE
};
