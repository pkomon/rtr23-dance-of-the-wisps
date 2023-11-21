#pragma once

#include "config.h"

namespace vkImage {

    using stbi_uc = unsigned char;
    struct TextureInputBundle {
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;
        const char *fileName;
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

    class Texture {
    public:
        Texture(TextureInputBundle inputBundle);
        ~Texture();

        void use(vk::CommandBuffer commandBuffer,
                 vk::PipelineLayout pipelineLayout);
    
    private:
        int width, height, channels;
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;
        const char *fileName;
        stbi_uc *pixels;

        // resources
        vk::Image image;
        vk::DeviceMemory imageMemory;
        vk::ImageView imageView;
        vk::Sampler sampler;

        // resource descriptors
        vk::DescriptorSetLayout layout;
        vk::DescriptorSet descriptorSet;
        vk::DescriptorPool descriptorPool;

        vk::CommandBuffer commandBuffer;
        vk::Queue queue;

        void load();
        void populate();
        void makeView();
        void makeSampler();
        void makeDescriptorSet();
    };
}
