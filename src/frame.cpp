#include "frame.h"
#include "image.h"
#include "memory.h"
#include "scene.h"

void vkUtil::SwapChainFrame::makeDescriptorResources(
    vk::Device logicalDevice, vk::PhysicalDevice physicalDevice,
    size_t triangleSize, size_t triangleIndexSize, size_t bvhSize) {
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

    // triangle buffer
    triangleBuffer = vkUtil::createBuffer(input);
    triangleBuffer.createResources(logicalDevice);

    // scene buffer
    input.size = sizeof(SceneData);
    input.usageFlags = vk::BufferUsageFlagBits::eUniformBuffer;
    sceneBuffer = vkUtil::createBuffer(input);
    sceneBuffer.createResources(logicalDevice);

    // triangle index buffer
    input.size = triangleIndexSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    triangleIndexBuffer = vkUtil::createBuffer(input);
    triangleIndexBuffer.createResources(logicalDevice);

    // (bottom level) bvh node buffer
    input.size = bvhSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    bvhNodeBuffer = vkUtil::createBuffer(input);
    bvhNodeBuffer.createResources(logicalDevice);
}

void vkUtil::SwapChainFrame::writeDescriptorSet() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::recordWriteOperations() {

    vk::WriteDescriptorSet colorBufferOp, triangleBufferOp, sceneBufferOp,
        triangleIndexBufferOp, bvhNodeBufferOp;

    // color buffer (i.e. image)
    colorBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    colorBufferOp.dstBinding = 0;
    colorBufferOp.dstArrayElement = 0;
    colorBufferOp.descriptorCount = 1;
    colorBufferOp.descriptorType = vk::DescriptorType::eStorageImage;
    colorBufferOp.pImageInfo = &colorBufferDescriptor;

    // triangle buffer
    triangleBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    triangleBufferOp.dstBinding = 1;
    triangleBufferOp.dstArrayElement = 0;
    triangleBufferOp.descriptorCount = 1;
    triangleBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    triangleBufferOp.pBufferInfo = &(triangleBuffer.descriptor);

    // scene buffer
    sceneBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    sceneBufferOp.dstBinding = 2;
    sceneBufferOp.dstArrayElement = 0;
    sceneBufferOp.descriptorCount = 1;
    sceneBufferOp.descriptorType = vk::DescriptorType::eUniformBuffer;
    sceneBufferOp.pBufferInfo = &(sceneBuffer.descriptor);

    // triangle index buffer
    triangleIndexBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    triangleIndexBufferOp.dstBinding = 3;
    triangleIndexBufferOp.dstArrayElement = 0;
    triangleIndexBufferOp.descriptorCount = 1;
    triangleIndexBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    triangleIndexBufferOp.pBufferInfo = &(triangleIndexBuffer.descriptor);

    // (bottom level) bvh node buffer
    bvhNodeBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    bvhNodeBufferOp.dstBinding = 4;
    bvhNodeBufferOp.dstArrayElement = 0;
    bvhNodeBufferOp.descriptorCount = 1;
    bvhNodeBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    bvhNodeBufferOp.pBufferInfo = &(bvhNodeBuffer.descriptor);

    writeOps = {colorBufferOp, triangleBufferOp, sceneBufferOp,
                triangleIndexBufferOp, bvhNodeBufferOp};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    triangleBuffer.destroy(logicalDevice);
    sceneBuffer.destroy(logicalDevice);
    triangleIndexBuffer.destroy(logicalDevice);
    bvhNodeBuffer.destroy(logicalDevice);
}
