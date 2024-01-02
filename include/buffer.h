#pragma once

#include "config.h"

namespace vkUtil {
    class Buffer {

    public:
        vk::Buffer buffer;
        vk::DeviceMemory deviceMemory;
        size_t size;
        vk::DescriptorBufferInfo descriptor;

        void createResources(vk::Device logicalDevice);
        void copyMemory(const void *data, size_t size);
        void destroy(vk::Device logicalDevice);

    private:
        void *writeLocation;
    };
}