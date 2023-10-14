#pragma once
#include "config.h"
#include "storage_image.h"

namespace vkUtil {

    class SwapChainFrame {
    public:
        vk::PhysicalDevice physicalDevice;
        vk::Device logicalDevice;

        // swapchain related
        vk::Image image;
        vk::ImageView imageView;
        std::unordered_map<PipelineTypes, vk::Framebuffer> typeToFrameBuffer;
        int width, height;

        vk::CommandBuffer commandBuffer;

        // synch related
        vk::Semaphore imageAvailable, renderFinished;
        vk::Fence inFlight;

        // resources
        vkImage::StorageImage *colorBuffer = nullptr;

        // resource descriptors
        vk::DescriptorImageInfo colorBufferDescriptor;
        vk::DescriptorBufferInfo camVectorDescriptor;
        std::unordered_map<PipelineTypes, vk::DescriptorSet>
            typeToDescriptorSet;

        // write operations
        std::vector<vk::WriteDescriptorSet> writeOps;

        void make_descriptor_resources();
        void write_descriptor_set();
        void record_write_operations();
        void destroy();
    };

}