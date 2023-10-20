#include "frame.h"
#include "image.h"
#include "memory.h"
#include "scene.h"

void vkUtil::SwapChainFrame::makeDescriptorResources(
    vk::Device logicalDevice, vk::PhysicalDevice physicalDevice,
    size_t triangleSize) {
    colorBufferDescriptor.imageLayout = vk::ImageLayout::eGeneral;
    colorBufferDescriptor.imageView = imageView;
    colorBufferDescriptor.sampler = nullptr;

    vkUtil::BufferInputBundle input;
    input.logicalDevice = logicalDevice;
    input.memoryProps = vk::MemoryPropertyFlagBits::eHostVisible |
                        vk::MemoryPropertyFlagBits::eHostCoherent;
    input.physicalDevice = physicalDevice;
    input.size = triangleSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;

    triangleBuffer = vkUtil::createBuffer(input);
    triangleBuffer.createResources(logicalDevice);

    input.size = sizeof(SceneData);
    input.usageFlags = vk::BufferUsageFlagBits::eUniformBuffer;
    sceneBuffer = vkUtil::createBuffer(input);
    sceneBuffer.createResources(logicalDevice);
}

void vkUtil::SwapChainFrame::writeDescriptorSet() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::recordWriteOperations() {

    vk::WriteDescriptorSet colorBufferOp, triangleBufferOp, sceneBufferOp;

    colorBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    colorBufferOp.dstBinding = 0;
    colorBufferOp.dstArrayElement = 0;
    colorBufferOp.descriptorCount = 1;
    colorBufferOp.descriptorType = vk::DescriptorType::eStorageImage;
    colorBufferOp.pImageInfo = &colorBufferDescriptor;

    triangleBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    triangleBufferOp.dstBinding = 1;
    triangleBufferOp.dstArrayElement = 0;
    triangleBufferOp.descriptorCount = 1;
    triangleBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    triangleBufferOp.pBufferInfo = &(triangleBuffer.descriptor);

    sceneBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    sceneBufferOp.dstBinding = 2;
    sceneBufferOp.dstArrayElement = 0;
    sceneBufferOp.descriptorCount = 1;
    sceneBufferOp.descriptorType = vk::DescriptorType::eUniformBuffer;
    sceneBufferOp.pBufferInfo = &(sceneBuffer.descriptor);

    writeOps = {colorBufferOp, triangleBufferOp, sceneBufferOp};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    triangleBuffer.destroy(logicalDevice);
    sceneBuffer.destroy(logicalDevice);
}
