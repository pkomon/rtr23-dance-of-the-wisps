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
        vkUtil::Buffer bottomLevelBVHBuffer;
        vkUtil::Buffer topLevelBVHBuffer;
        vkUtil::Buffer objMeshIndexBuffer;
        vkUtil::Buffer topLevelLeafNodesBuffer;
        vkUtil::Buffer emitterDataBuffer;

        // resource descriptors
        vk::DescriptorImageInfo colorBufferDescriptor;
        std::unordered_map<DescriptorSetTypes, vk::DescriptorSet>
            typeToDescriptorSet;

        // write operations
        std::vector<vk::WriteDescriptorSet> writeOps;

        void makeDescriptorResources(vk::Device logicalDevice,
                                     vk::PhysicalDevice physicalDevice,
                                     size_t triangleSize,
                                     size_t triangleIndexSize,
                                     size_t bottomLevelBVHSize,
                                     size_t topLevelBVHSize,
                                     size_t objMeshIndicesSize,
                                     size_t topLevelLeafNodesSize,
                                     size_t emitterDataSize);
        void writeDescriptorSet();
        void recordWriteOperations();
        void destroy();
    };

}