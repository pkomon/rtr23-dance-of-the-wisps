#include "frame.h"
#include "image.h"
#include "memory.h"

void vkUtil::SwapChainFrame::make_descriptor_resources() {
    colorBufferDescriptor.imageLayout = vk::ImageLayout::eGeneral;
    colorBufferDescriptor.imageView = imageView;
    colorBufferDescriptor.sampler = nullptr;
}

void vkUtil::SwapChainFrame::write_descriptor_set() {
    logicalDevice.updateDescriptorSets(writeOps, nullptr);
}

void vkUtil::SwapChainFrame::record_write_operations() {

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
    logicalDevice.destroyFramebuffer(typeToFrameBuffer[PipelineTypes::SCREEN]);
    logicalDevice.destroyFence(inFlight);
    logicalDevice.destroySemaphore(imageAvailable);
    logicalDevice.destroySemaphore(renderFinished);
    delete colorBuffer;
}
