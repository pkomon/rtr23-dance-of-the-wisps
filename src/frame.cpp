#include "frame.h"
#include "image.h"
#include "memory.h"

void vkUtil::SwapChainFrame::make_descriptor_resources() {
    BufferInput bufferInput;

    // camera data
    bufferInput.logicalDevice = logicalDevice;
    bufferInput.physicalDevice = physicalDevice;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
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
    modelBufferWriteLocation =
        logicalDevice.mapMemory(modelBuffer.bufferMemory, 0,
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
    modelBufferDescriptor.range = MaxModelTransformsSize * sizeof(glm::mat4);
}

void vkUtil::SwapChainFrame::make_depth_resources() {
    depthFormat = vkImage::find_supported_format(
        physicalDevice, {vk::Format::eD32Sfloat, vk::Format::eD24UnormS8Uint},
        vk::ImageTiling::eOptimal,
        vk::FormatFeatureFlagBits::eDepthStencilAttachment);

    vkImage::ImageInputBundle imgBundle;
    imgBundle.logicalDevice = logicalDevice;
    imgBundle.physicalDevice = physicalDevice;
    imgBundle.tiling = vk::ImageTiling::eOptimal;
    imgBundle.usage = vk::ImageUsageFlagBits::eDepthStencilAttachment;
    imgBundle.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    imgBundle.width = width;
    imgBundle.height = height;
    imgBundle.format = depthFormat;

    depthBuffer = vkImage::make_image(imgBundle);
    depthBufferMemory = vkImage::make_image_memory(imgBundle, depthBuffer);
    depthBufferView =
        vkImage::make_image_view(logicalDevice, depthBuffer, depthFormat,
                                 vk::ImageAspectFlagBits::eDepth);
}

void vkUtil::SwapChainFrame::write_descriptor_set() {
    vk::WriteDescriptorSet writeInfo;

    // camera related
    writeInfo.dstSet = descriptorSet;
    writeInfo.dstBinding = 0;
    writeInfo.dstArrayElement = 0;
    writeInfo.descriptorCount = 1;
    writeInfo.descriptorType = vk::DescriptorType::eUniformBuffer;
    writeInfo.pBufferInfo = &uniformBufferDescriptor;

    logicalDevice.updateDescriptorSets(writeInfo, nullptr);

    // model transform related
    vk::WriteDescriptorSet writeInfo2;
    writeInfo2.dstSet = descriptorSet;
    writeInfo2.dstBinding = 1;
    writeInfo2.dstArrayElement = 0;
    writeInfo2.descriptorCount = 1;
    writeInfo2.descriptorType = vk::DescriptorType::eStorageBuffer;
    writeInfo2.pBufferInfo = &modelBufferDescriptor;

    logicalDevice.updateDescriptorSets(writeInfo2, nullptr);
}

void vkUtil::SwapChainFrame::destroy() {

    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFramebuffer(frameBuffer);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);

    logicalDevice.unmapMemory(cameraDataBuffer.bufferMemory);
    logicalDevice.freeMemory(cameraDataBuffer.bufferMemory);
    logicalDevice.destroyBuffer(cameraDataBuffer.vkBuffer);

    logicalDevice.unmapMemory(modelBuffer.bufferMemory);
    logicalDevice.freeMemory(modelBuffer.bufferMemory);
    logicalDevice.destroyBuffer(modelBuffer.vkBuffer);

    logicalDevice.destroyImage(depthBuffer);
    logicalDevice.freeMemory(depthBufferMemory);
    logicalDevice.destroyImageView(depthBufferView);
}
