#pragma once

#include "config.h"
#include "stb_image.h"

namespace vkImage {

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
    };

    struct ImageLayoutTransitionJob {
        vk::CommandBuffer commandBuffer;
        vk::Queue queue;
        vk::Image image;
        vk::ImageLayout oldLayout, newLayout;
    };

    struct BufferImageCopyJob {
        vk::CommandBuffer commandBuffer;
        vk::Queue queue;
        vk::Buffer srcBuffer;
        vk::Image dstImage;
        int width, height;
    };

    class Texture {
    public:
        Texture(TextureInputBundle inputBundle);

        void use(vk::CommandBuffer commandBuffer,
                 vk::PipelineLayout pipelineLayout);

        ~Texture();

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
        void make_view();
        void make_sampler();
        void make_descriptor_set();
    };

    vk::Image make_image(ImageInputBundle input);

    vk::DeviceMemory make_image_memory(ImageInputBundle input, vk::Image image);

    void transition_image_layout(ImageLayoutTransitionJob job);

    void copy_buffer_to_image(BufferImageCopyJob job);

    vk::ImageView make_image_view(vk::Device logicalDevice, vk::Image image,
                                  vk::Format format,
                                  vk::ImageAspectFlags aspectFlags);

    vk::Format find_supported_format(vk::PhysicalDevice physicalDevice,
                                     const std::vector<vk::Format> &candidates,
                                     vk::ImageTiling tiling,
                                     vk::FormatFeatureFlags features);
}
