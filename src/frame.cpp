#include "frame.h"
#include "image.h"
#include "memory.h"

void vkUtil::SwapChainFrame::makeDescriptorResources() {
    colorBufferDescriptor.imageLayout = vk::ImageLayout::eGeneral;
    colorBufferDescriptor.imageView = imageView;
    colorBufferDescriptor.sampler = nullptr;
}

void vkUtil::SwapChainFrame::writeDescriptorSet() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::recordWriteOperations() {

    vk::WriteDescriptorSet colorBufferOp;

    colorBufferOp.dstSet = typeToDescriptorSet[PipelineTypes::RAYTRACE];
    colorBufferOp.dstBinding = 0;
    colorBufferOp.dstArrayElement = 0;
    colorBufferOp.descriptorCount = 1;
    colorBufferOp.descriptorType = vk::DescriptorType::eStorageImage;
    colorBufferOp.pImageInfo = &colorBufferDescriptor;

    logicalDevice.updateDescriptorSets({colorBufferOp}, nullptr);

    writeOps = {};
}

void vkUtil::SwapChainFrame::destroy() {
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
}
