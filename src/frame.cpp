#include "frame.h"
#include "image.h"
#include "memory.h"

void vkUtil::SwapChainFrame::make_descriptor_resources() {}

void vkUtil::SwapChainFrame::write_descriptor_set() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::record_write_operations() {

    vk::WriteDescriptorSet camVectorWriteOp, colorBufferWriteOp,
        colorBufferReadOp;

    colorBufferWriteOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    colorBufferWriteOp.dstBinding = 0;
    colorBufferWriteOp.dstArrayElement = 0;
    colorBufferWriteOp.descriptorCount = 1;
    colorBufferWriteOp.descriptorType = vk::DescriptorType::eStorageImage;
    colorBufferWriteOp.pImageInfo = &(colorBuffer->writeDesc);

    colorBufferReadOp.dstSet = typeToDescriptorSet[PipelineTypes::SCREEN];
    colorBufferReadOp.dstBinding = 0;
    colorBufferReadOp.dstArrayElement = 0;
    colorBufferReadOp.descriptorCount = 1;
    colorBufferReadOp.descriptorType =
        vk::DescriptorType::eCombinedImageSampler;
    colorBufferReadOp.pImageInfo = &(colorBuffer->readDesc);

    logicalDevice.updateDescriptorSets({colorBufferWriteOp, colorBufferReadOp},
                                       nullptr);

    writeOps = {};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFramebuffer(typeToFrameBuffer[PipelineTypes::SCREEN]);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    delete colorBuffer;
}
