#pragma once

#include "config.h"
#include "image.h"

namespace vkImage {

    class StorageImage {
    public:
        StorageImage(vk::PhysicalDevice physicalDevice,
                     vk::Device logicalDevice, uint32_t width, uint32_t height);
        ~StorageImage();
        
        void initialize(vk::CommandBuffer commandBuffer, vk::Queue queue);

        // descriptors
        vk::DescriptorImageInfo writeDesc, readDesc;

        // resources
        vk::Image img;
        vk::DeviceMemory imgMemory;
        vk::ImageView imgView;
        vk::Sampler sampler;

    private:
        int width, height;
        vk::Device logicalDevice;
        vk::PhysicalDevice physicalDevice;

        void makeView();
        void makeSampler();
        void makeDescriptors();
    };
}