#pragma once

#include "config.h"
#include "stb_image.h"
#include "image.h"

namespace vkImage {

    class Texture {
    public:
        void load(TextureInputBundle inputBundle);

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
}
