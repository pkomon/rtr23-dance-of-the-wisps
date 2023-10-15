#include "frame.h"
#include "image.h"
#include "memory.h"
#include "scene.h"

void vkUtil::SwapChainFrame::makeDescriptorResources(
    vk::Device logicalDevice, vk::PhysicalDevice physicalDevice,
    size_t sphereSize) {
    colorBufferDescriptor.imageLayout = vk::ImageLayout::eGeneral;
    colorBufferDescriptor.imageView = imageView;
    colorBufferDescriptor.sampler = nullptr;

    vkUtil::BufferInputBundle input;
    input.logicalDevice = logicalDevice;
    input.memoryProps = vk::MemoryPropertyFlagBits::eHostVisible |
                        vk::MemoryPropertyFlagBits::eHostCoherent;
    input.physicalDevice = physicalDevice;
    input.size = sphereSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;

    sphereBuffer = vkUtil::createBuffer(input);
    sphereBuffer.createResources(logicalDevice);

    input.size = sizeof(SceneData);
    input.usageFlags = vk::BufferUsageFlagBits::eUniformBuffer;
    sceneBuffer = vkUtil::createBuffer(input);
    sceneBuffer.createResources(logicalDevice);
}

void vkUtil::SwapChainFrame::writeDescriptorSet() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::recordWriteOperations() {

    vk::WriteDescriptorSet colorBufferOp, sphereBufferOp, sceneBufferOp;

    colorBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    colorBufferOp.dstBinding = 0;
    colorBufferOp.dstArrayElement = 0;
    colorBufferOp.descriptorCount = 1;
    colorBufferOp.descriptorType = vk::DescriptorType::eStorageImage;
    colorBufferOp.pImageInfo = &colorBufferDescriptor;

    sphereBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    sphereBufferOp.dstBinding = 1;
    sphereBufferOp.dstArrayElement = 0;
    sphereBufferOp.descriptorCount = 1;
    sphereBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    sphereBufferOp.pBufferInfo = &(sphereBuffer.descriptor);

    sceneBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    sceneBufferOp.dstBinding = 2;
    sceneBufferOp.dstArrayElement = 0;
    sceneBufferOp.descriptorCount = 1;
    sceneBufferOp.descriptorType = vk::DescriptorType::eUniformBuffer;
    sceneBufferOp.pBufferInfo = &(sceneBuffer.descriptor);

    writeOps = {colorBufferOp, sphereBufferOp, sceneBufferOp};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    sphereBuffer.destroy(logicalDevice);
    sceneBuffer.destroy(logicalDevice);
}
