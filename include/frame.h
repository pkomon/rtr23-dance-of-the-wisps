#pragma once
#include "config.h"
#include "memory.h"

namespace vkUtil {

    struct CameraData {
        glm::mat4 view;
        glm::mat4 projection;
        glm::mat4 viewProjection;
    };

    struct SwapChainFrame {
        // swapchain related
        vk::Image image;
        vk::ImageView imageView;
        vk::Framebuffer frameBuffer;

        vk::CommandBuffer commandBuffer;

        // synch related
        vk::Semaphore imageAvailable, renderFinished;
        vk::Fence inFlight;

        // resources
        CameraData cameraData;
        Buffer cameraDataBuffer;
        void *cameraDataWriteLocation;
        std::vector<glm::mat4> modelTransforms;
        Buffer modelBuffer;
        void *modelBufferWriteLocation;

        // resource descriptors
        vk::DescriptorBufferInfo uniformBufferDescriptor;
        vk::DescriptorBufferInfo modelBufferDescriptor;
        vk::DescriptorSet descriptorSet;

        void make_descriptor_resources(vk::Device logicalDevice,
                                       vk::PhysicalDevice physicalDevice) {
            BufferInput bufferInput;

            // camera data
            bufferInput.logicalDevice = logicalDevice;
            bufferInput.physicalDevice = physicalDevice;
            bufferInput.memoryProperties =
                vk::MemoryPropertyFlagBits::eHostVisible |
                vk::MemoryPropertyFlagBits::eHostCoherent;
            bufferInput.size = sizeof(CameraData);
            bufferInput.usage = vk::BufferUsageFlagBits::eUniformBuffer;
            cameraDataBuffer = vkUtil::createBuffer(bufferInput);
            cameraDataWriteLocation = logicalDevice.mapMemory(
                cameraDataBuffer.bufferMemory, 0, sizeof(CameraData));

            // model transforms
            const int MaxModelTransformsSize = 1024;
            bufferInput.size = MaxModelTransformsSize * sizeof(glm::mat4);
            bufferInput.usage = vk::BufferUsageFlagBits::eStorageBuffer;
            modelBuffer = vkUtil::createBuffer(bufferInput);
            modelBufferWriteLocation = logicalDevice.mapMemory(
                modelBuffer.bufferMemory, 0,
                MaxModelTransformsSize * sizeof(glm::mat4));

            modelTransforms.reserve(MaxModelTransformsSize);
            for (int i = 0; i < MaxModelTransformsSize; i++) {
                modelTransforms.push_back(glm::mat4(1.0f));
            }

            // camera data
            uniformBufferDescriptor.buffer = cameraDataBuffer.vkBuffer;
            uniformBufferDescriptor.offset = 0;
            uniformBufferDescriptor.range = sizeof(CameraData);

            // model transforms
            modelBufferDescriptor.buffer = modelBuffer.vkBuffer;
            modelBufferDescriptor.offset = 0;
            modelBufferDescriptor.range =
                MaxModelTransformsSize * sizeof(glm::mat4);
        }

        void write_descriptor_set(vk::Device device) {
            vk::WriteDescriptorSet writeInfo;

            // camera related
            writeInfo.dstSet = descriptorSet;
            writeInfo.dstBinding = 0;
            writeInfo.dstArrayElement = 0;
            writeInfo.descriptorCount = 1;
            writeInfo.descriptorType = vk::DescriptorType::eUniformBuffer;
            writeInfo.pBufferInfo = &uniformBufferDescriptor;

            device.updateDescriptorSets(writeInfo, nullptr);

            // model transform related
            vk::WriteDescriptorSet writeInfo2;
            writeInfo2.dstSet = descriptorSet;
            writeInfo2.dstBinding = 1;
            writeInfo2.dstArrayElement = 0;
            writeInfo2.descriptorCount = 1;
            writeInfo2.descriptorType = vk::DescriptorType::eStorageBuffer;
            writeInfo2.pBufferInfo = &modelBufferDescriptor;

            device.updateDescriptorSets(writeInfo2, nullptr);
        }
    };

}