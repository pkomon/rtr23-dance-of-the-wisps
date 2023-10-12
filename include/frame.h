#pragma once
#include "config.h"
#include "memory.h"

namespace vkUtil {

    struct CameraMatrices {
        glm::mat4 view;
        glm::mat4 projection;
        glm::mat4 viewProjection;
    };

    struct CameraVectors {
        glm::vec4 forwards;
        glm::vec4 right;
        glm::vec4 up;
    };

    class SwapChainFrame {
    public:
        vk::PhysicalDevice physicalDevice;
        vk::Device logicalDevice;

        // swapchain related
        vk::Image image;
        vk::ImageView imageView;
        std::unordered_map<PipelineTypes, vk::Framebuffer> typeToFrameBuffer;
        vk::Image depthBuffer;
        vk::DeviceMemory depthBufferMemory;
        vk::ImageView depthBufferView;
        vk::Format depthFormat;
        int width, height;

        vk::CommandBuffer commandBuffer;

        // synch related
        vk::Semaphore imageAvailable, renderFinished;
        vk::Fence inFlight;

        // resources
        CameraMatrices camMatrixData;
        Buffer camMatrixBuffer;
        void *camMatrixDataWriteLocation;
        CameraVectors camVectorData;
        Buffer camVectorBuffer;
        void *camVectorDataWriteLocation;
        std::vector<glm::mat4> modelTransforms;
        Buffer modelBuffer;
        void *modelBufferWriteLocation;

        // resource descriptors
        vk::DescriptorBufferInfo camVectorDescriptor, camMatrixDescriptor,
            modelBufferDescriptor;
        std::unordered_map<PipelineTypes, vk::DescriptorSet>
            typeToDescriptorSet;

        // write operations
        std::vector<vk::WriteDescriptorSet> writeOps;

        void make_descriptor_resources();
        void make_depth_resources();
        void write_descriptor_set();
        void record_write_operations();
        void destroy();
    };

}