#pragma once
#include "config.h"
#include "memory.h"

namespace vkUtil {

    class SwapChainFrame {
    public:
        vk::PhysicalDevice physicalDevice;
        vk::Device logicalDevice;

        // swapchain related
        vk::Image image;
        vk::ImageView imageView;
        int width, height;

        vk::CommandBuffer commandBuffer;

        // synch related
        vk::Semaphore imageAvailable, renderFinished;
        vk::Fence inFlight;

        // resources
        vkUtil::Buffer triangleBuffer;
        vkUtil::Buffer triangleIndexBuffer;
        vkUtil::Buffer sceneBuffer;
        vkUtil::Buffer bvhNodeBuffer;

        // resource descriptors
        vk::DescriptorImageInfo colorBufferDescriptor;
        std::unordered_map<PipelineTypes, vk::DescriptorSet>
            typeToDescriptorSet;

        // write operations
        std::vector<vk::WriteDescriptorSet> writeOps;

        void makeDescriptorResources(vk::Device logicalDevice,
                                     vk::PhysicalDevice physicalDevice,
                                     size_t triangleSize,
                                     size_t triangleIndexSize, size_t bvhSize);
        void writeDescriptorSet();
        void recordWriteOperations();
        void destroy();
    };

}