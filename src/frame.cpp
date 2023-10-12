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
    bufferInput.size = sizeof(CameraVectors);
    bufferInput.usage = vk::BufferUsageFlagBits::eUniformBuffer;
    camVectorBuffer = vkUtil::createBuffer(bufferInput);
    camVectorDataWriteLocation = logicalDevice.mapMemory(
        camVectorBuffer.bufferMemory, 0, sizeof(CameraVectors));

    bufferInput.size = sizeof(CameraMatrices);
    camMatrixBuffer = vkUtil::createBuffer(bufferInput);
    camMatrixDataWriteLocation = logicalDevice.mapMemory(
        camMatrixBuffer.bufferMemory, 0, sizeof(CameraMatrices));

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
    camVectorDescriptor.buffer = camVectorBuffer.vkBuffer;
    camVectorDescriptor.offset = 0;
    camVectorDescriptor.range = sizeof(CameraVectors);

    camMatrixDescriptor.buffer = camMatrixBuffer.vkBuffer;
    camMatrixDescriptor.offset = 0;
    camMatrixDescriptor.range = sizeof(CameraMatrices);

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
    imgBundle.arrayCount = 1;

    depthBuffer = vkImage::make_image(imgBundle);
    depthBufferMemory = vkImage::make_image_memory(imgBundle, depthBuffer);
    depthBufferView = vkImage::make_image_view(
        logicalDevice, depthBuffer, depthFormat,
        vk::ImageAspectFlagBits::eDepth, vk::ImageViewType::e2D, 1);
}

void vkUtil::SwapChainFrame::write_descriptor_set() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::record_write_operations() {

    // camera related
    vk::WriteDescriptorSet camVectorWrite;
    camVectorWrite.dstSet = typeToDescriptorSet[PipelineTypes::SKY];
    camVectorWrite.dstBinding = 0;
    camVectorWrite.dstArrayElement = 0;
    camVectorWrite.descriptorCount = 1;
    camVectorWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
    camVectorWrite.pBufferInfo = &camVectorDescriptor;

    vk::WriteDescriptorSet camMatrixWrite;
    camMatrixWrite.dstSet = typeToDescriptorSet[PipelineTypes::STANDARD];
    camMatrixWrite.dstBinding = 0;
    camMatrixWrite.dstArrayElement = 0;
    camMatrixWrite.descriptorCount = 1;
    camMatrixWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
    camMatrixWrite.pBufferInfo = &camMatrixDescriptor;

    // model transform related
    vk::WriteDescriptorSet modelMatrixWrite;
    modelMatrixWrite.dstSet = typeToDescriptorSet[PipelineTypes::STANDARD];
    modelMatrixWrite.dstBinding = 1;
    modelMatrixWrite.dstArrayElement = 0;
    modelMatrixWrite.descriptorCount = 1;
    modelMatrixWrite.descriptorType = vk::DescriptorType::eStorageBuffer;
    modelMatrixWrite.pBufferInfo = &modelBufferDescriptor;

    writeOps = {{camVectorWrite, camMatrixWrite, modelMatrixWrite}};
}

void vkUtil::SwapChainFrame::destroy() {

    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFramebuffer(typeToFrameBuffer[PipelineTypes::SKY]);
    logicalDevice.destroyFramebuffer(
        typeToFrameBuffer[PipelineTypes::STANDARD]);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);

    logicalDevice.unmapMemory(camVectorBuffer.bufferMemory);
    logicalDevice.freeMemory(camVectorBuffer.bufferMemory);
    logicalDevice.destroyBuffer(camVectorBuffer.vkBuffer);

    logicalDevice.unmapMemory(camMatrixBuffer.bufferMemory);
    logicalDevice.freeMemory(camMatrixBuffer.bufferMemory);
    logicalDevice.destroyBuffer(camMatrixBuffer.vkBuffer);

    logicalDevice.unmapMemory(modelBuffer.bufferMemory);
    logicalDevice.freeMemory(modelBuffer.bufferMemory);
    logicalDevice.destroyBuffer(modelBuffer.vkBuffer);

    logicalDevice.destroyImage(depthBuffer);
    logicalDevice.freeMemory(depthBufferMemory);
    logicalDevice.destroyImageView(depthBufferView);
}
