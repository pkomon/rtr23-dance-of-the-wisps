#pragma once

#include "config.h"

namespace vkImage {

    struct TextureInputBundle {
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;
        std::vector<const char *> fileNames;
        vk::CommandBuffer commandBuffer;
        vk::Queue queue;
        vk::DescriptorSetLayout layout;
        vk::DescriptorPool descriptorPool;
    };

    struct ImageInputBundle {
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;
        int width, height;
        vk::ImageTiling tiling;
        vk::ImageUsageFlags usage;
        vk::MemoryPropertyFlags memoryProperties;
        vk::Format format;
        uint32_t arrayCount;
        vk::ImageCreateFlags flags;
    };

    struct ImageLayoutTransitionJob {
        vk::CommandBuffer commandBuffer;
        vk::Queue queue;
        vk::Image image;
        vk::ImageLayout oldLayout, newLayout;
        uint32_t arrayCount;
    };

    struct BufferImageCopyJob {
        vk::CommandBuffer commandBuffer;
        vk::Queue queue;
        vk::Buffer srcBuffer;
        vk::Image dstImage;
        int width, height;
        uint32_t arrayCount;
    };

    vk::Image makeImage(ImageInputBundle input);
    vk::DeviceMemory makeImageMemory(ImageInputBundle input, vk::Image image);
    void transitionImageLayout(ImageLayoutTransitionJob job);
    void copyBufferToImage(BufferImageCopyJob job);
    vk::ImageView makeImageView(vk::Device logicalDevice, vk::Image image,
                                vk::Format format,
                                vk::ImageAspectFlags aspectFlags,
                                vk::ImageViewType type, uint32_t arrayCount);
    vk::Format findSupportedFormat(vk::PhysicalDevice physicalDevice,
                                   const std::vector<vk::Format> &candidates,
                                   vk::ImageTiling tiling,
                                   vk::FormatFeatureFlags features);
}
