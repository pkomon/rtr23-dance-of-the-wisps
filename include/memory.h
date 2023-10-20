#pragma once

#include "config.h"
#include "buffer.h"

namespace vkUtil {
    struct BufferInputBundle {
        size_t size;
        vk::BufferUsageFlags usageFlags;
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;
        vk::MemoryPropertyFlags memoryProps;
    };

    vkUtil::Buffer createBuffer(BufferInputBundle input);
    uint32_t findMemoryTypeIndex(vk::PhysicalDevice physicalDevice,
                                 uint32_t supportedMemoryIndices,
                                 vk::MemoryPropertyFlags requestedProps);
    void allocatedBufferMemory(vkUtil::Buffer &buffer,
                               const BufferInputBundle &input);
    void copyBuffer(vkUtil::Buffer &srcBuffer, vkUtil::Buffer &dstBuffer,
                    vk::DeviceSize size, vk::Queue queue,
                    vk::CommandBuffer commandBuffer);
}
