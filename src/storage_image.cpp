#include "storage_image.h"

vkImage::StorageImage::StorageImage(vk::PhysicalDevice physicalDevice,
                                    vk::Device logicalDevice, uint32_t width,
                                    uint32_t height) {
    this->logicalDevice = logicalDevice;
    this->physicalDevice = physicalDevice;

    ImageInputBundle imgInput;
    imgInput.logicalDevice = logicalDevice;
    imgInput.physicalDevice = physicalDevice;
    imgInput.format = vk::Format::eR8G8B8A8Unorm;
    imgInput.width = width;
    imgInput.height = height;
    imgInput.arrayCount = 1;
    imgInput.tiling = vk::ImageTiling::eOptimal;
    imgInput.usage =
        vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eSampled;
    imgInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;

    img = make_image(imgInput);
    imgMemory = make_image_memory(imgInput, img);
}

vkImage::StorageImage::~StorageImage() {
    logicalDevice.freeMemory(imgMemory);
    logicalDevice.destroyImage(img);
    logicalDevice.destroyImageView(imgView);
    logicalDevice.destroySampler(sampler);
}

void vkImage::StorageImage::initialize(vk::CommandBuffer commandBuffer,
                                       vk::Queue queue) {
    ImageLayoutTransitionJob transitionJob;
    transitionJob.commandBuffer = commandBuffer;
    transitionJob.queue = queue;
    transitionJob.image = img;
    transitionJob.oldLayout = vk::ImageLayout::eUndefined;
    transitionJob.newLayout = vk::ImageLayout::eGeneral;
    transitionJob.arrayCount = 1;
    transition_image_layout(transitionJob);

    makeView();
    makeSampler();
    makeDescriptors();
}

void vkImage::StorageImage::makeView() {
    imgView = make_image_view(logicalDevice, img, vk::Format::eR8G8B8A8Unorm,
                              vk::ImageAspectFlagBits::eColor,
                              vk::ImageViewType::e2D, 1);
}

void vkImage::StorageImage::makeSampler() {
    vk::SamplerCreateInfo samplerInfo;
    samplerInfo.flags = vk::SamplerCreateFlags();
    samplerInfo.minFilter = vk::Filter::eNearest;
    samplerInfo.magFilter = vk::Filter::eLinear;
    samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
    samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
    samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat;
    samplerInfo.anisotropyEnable = false;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.borderColor = vk::BorderColor::eIntOpaqueBlack;
    samplerInfo.unnormalizedCoordinates = false;
    samplerInfo.compareEnable = false;
    samplerInfo.compareOp = vk::CompareOp::eAlways;
    samplerInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;

    try {
        sampler = logicalDevice.createSampler(samplerInfo);
    } catch (vk::SystemError err) {
        throw std::runtime_error("Failed to create sampler!");
    }
}

void vkImage::StorageImage::makeDescriptors() {
    writeDesc.imageLayout = vk::ImageLayout::eGeneral;
    writeDesc.imageView = imgView;
    writeDesc.sampler = nullptr;

    readDesc.imageLayout = vk::ImageLayout::eGeneral;
    readDesc.imageView = imgView;
    readDesc.sampler = sampler;
}
