#include "frame.h"
#include "image.h"
#include "memory.h"
#include "scene.h"

void vkUtil::SwapChainFrame::makeDescriptorResources(
    vk::Device logicalDevice, vk::PhysicalDevice physicalDevice,
    size_t triangleSize, size_t triangleIndexSize, size_t bottomLevelBVHSize,
    size_t topLevelBVHSize, size_t objMeshIndicesSize,
    size_t topLevelLeafNodesSize, size_t emitterDataSize) {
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
    input.size = bottomLevelBVHSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    bottomLevelBVHBuffer = vkUtil::createBuffer(input);
    bottomLevelBVHBuffer.createResources(logicalDevice);

    // (top level) bvh node buffer
    input.size = topLevelBVHSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    topLevelBVHBuffer = vkUtil::createBuffer(input);
    topLevelBVHBuffer.createResources(logicalDevice);

    // ObjMesh index buffer
    input.size = objMeshIndicesSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    objMeshIndexBuffer = vkUtil::createBuffer(input);
    objMeshIndexBuffer.createResources(logicalDevice);

    // top level leaf nodes buffer
    input.size = topLevelLeafNodesSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    topLevelLeafNodesBuffer = vkUtil::createBuffer(input);
    topLevelLeafNodesBuffer.createResources(logicalDevice);

    // emitter buffer
    input.size = emitterDataSize;
    input.usageFlags = vk::BufferUsageFlagBits::eStorageBuffer;
    emitterDataBuffer = vkUtil::createBuffer(input);
    emitterDataBuffer.createResources(logicalDevice);
}

void vkUtil::SwapChainFrame::writeDescriptorSet() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::recordWriteOperations() {

    vk::WriteDescriptorSet colorBufferOp, triangleBufferOp, sceneBufferOp,
        triangleIndexBufferOp, bottomLevelBVHNodeBufferOp,
        topLevelBVHNodeBufferOp, objMeshIndexBufferOp,
        topLevelLeafNodesBufferOp, emitterDataBufferOp;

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
    bottomLevelBVHNodeBufferOp.dstSet =
        typeToDescriptorSet[PipelineTypes::RAYTRACE];
    bottomLevelBVHNodeBufferOp.dstBinding = 4;
    bottomLevelBVHNodeBufferOp.dstArrayElement = 0;
    bottomLevelBVHNodeBufferOp.descriptorCount = 1;
    bottomLevelBVHNodeBufferOp.descriptorType =
        vk::DescriptorType::eStorageBuffer;
    bottomLevelBVHNodeBufferOp.pBufferInfo = &(bottomLevelBVHBuffer.descriptor);

    // (top level) bvh node buffer
    topLevelBVHNodeBufferOp.dstSet =
        typeToDescriptorSet[PipelineTypes::RAYTRACE];
    topLevelBVHNodeBufferOp.dstBinding = 5;
    topLevelBVHNodeBufferOp.dstArrayElement = 0;
    topLevelBVHNodeBufferOp.descriptorCount = 1;
    topLevelBVHNodeBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    topLevelBVHNodeBufferOp.pBufferInfo = &(topLevelBVHBuffer.descriptor);

    // ObjMesh index buffer
    objMeshIndexBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    objMeshIndexBufferOp.dstBinding = 6;
    objMeshIndexBufferOp.dstArrayElement = 0;
    objMeshIndexBufferOp.descriptorCount = 1;
    objMeshIndexBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    objMeshIndexBufferOp.pBufferInfo = &(objMeshIndexBuffer.descriptor);

    // top level leaf nodes buffer
    topLevelLeafNodesBufferOp.dstSet =
        typeToDescriptorSet[PipelineTypes::RAYTRACE];
    topLevelLeafNodesBufferOp.dstBinding = 7;
    topLevelLeafNodesBufferOp.dstArrayElement = 0;
    topLevelLeafNodesBufferOp.descriptorCount = 1;
    topLevelLeafNodesBufferOp.descriptorType =
        vk::DescriptorType::eStorageBuffer;
    topLevelLeafNodesBufferOp.pBufferInfo =
        &(topLevelLeafNodesBuffer.descriptor);

    // emitter data buffer
    emitterDataBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    emitterDataBufferOp.dstBinding = 8;
    emitterDataBufferOp.dstArrayElement = 0;
    emitterDataBufferOp.descriptorCount = 1;
    emitterDataBufferOp.descriptorType = vk::DescriptorType::eStorageBuffer;
    emitterDataBufferOp.pBufferInfo = &(emitterDataBuffer.descriptor);

    writeOps = {colorBufferOp,
                triangleBufferOp,
                sceneBufferOp,
                triangleIndexBufferOp,
                bottomLevelBVHNodeBufferOp,
                topLevelBVHNodeBufferOp,
                objMeshIndexBufferOp,
                topLevelLeafNodesBufferOp,
                emitterDataBufferOp};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    triangleBuffer.destroy(logicalDevice);
    sceneBuffer.destroy(logicalDevice);
    triangleIndexBuffer.destroy(logicalDevice);
    bottomLevelBVHBuffer.destroy(logicalDevice);
    topLevelBVHBuffer.destroy(logicalDevice);
    objMeshIndexBuffer.destroy(logicalDevice);
    topLevelLeafNodesBuffer.destroy(logicalDevice);
    emitterDataBuffer.destroy(logicalDevice);
}
