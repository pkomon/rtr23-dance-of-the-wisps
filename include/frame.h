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

        // resource descriptors
        vk::DescriptorBufferInfo uniformBufferDescriptor;
        vk::DescriptorSet descriptorSet;

        void make_camera_data_resources(vk::Device logicalDevice,
                                        vk::PhysicalDevice physicalDevice) {
            BufferInput bufferInput;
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

            uniformBufferDescriptor.buffer = cameraDataBuffer.vkBuffer;
            uniformBufferDescriptor.offset = 0;
            uniformBufferDescriptor.range = sizeof(CameraData);
        }

        void write_descriptor_set(vk::Device device) {
            vk::WriteDescriptorSet writeInfo;

            writeInfo.dstSet = descriptorSet;
            writeInfo.dstBinding = 0;
            writeInfo.dstArrayElement = 0;
            writeInfo.descriptorCount = 1;
            writeInfo.descriptorType = vk::DescriptorType::eUniformBuffer;
            writeInfo.pBufferInfo = &uniformBufferDescriptor;

            device.updateDescriptorSets(writeInfo, nullptr);
        }
    };

}