#include "image.h"
#define STB_IMAGE_IMPLEMENTATION
#include "descriptor.h"
#include "memory.h"
#include "single_time_commands.h"
#include "stb_image.h"

vk::Image vkImage::makeImage(ImageInputBundle input) {

    vk::ImageCreateInfo imageInfo;
    imageInfo.flags = vk::ImageCreateFlagBits() | input.flags;
    imageInfo.imageType = vk::ImageType::e2D;
    imageInfo.extent = vk::Extent3D(input.width, input.height, 1);
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = input.arrayCount;
    imageInfo.format = input.format;
    imageInfo.tiling = input.tiling;
    imageInfo.initialLayout = vk::ImageLayout::eUndefined;
    imageInfo.usage = input.usage;
    imageInfo.sharingMode = vk::SharingMode::eExclusive;
    imageInfo.samples = vk::SampleCountFlagBits::e1;

    try {
        return input.logicalDevice.createImage(imageInfo);
    } catch (vk::SystemError err) {
        std::cout << "Failed to create image!" << std::endl;
    }

    return nullptr;
}

vk::DeviceMemory vkImage::makeImageMemory(ImageInputBundle input,
                                          vk::Image image) {
    vk::MemoryRequirements requirements =
        input.logicalDevice.getImageMemoryRequirements(image);

    vk::MemoryAllocateInfo allocInfo;
    allocInfo.allocationSize = requirements.size;
    allocInfo.memoryTypeIndex = vkUtil::findMemoryTypeIndex(
        input.physicalDevice, requirements.memoryTypeBits,
        input.memoryProperties);

    try {
        vk::DeviceMemory imgMemory =
            input.logicalDevice.allocateMemory(allocInfo);
        input.logicalDevice.bindImageMemory(image, imgMemory, 0);
        return imgMemory;
    } catch (vk::SystemError err) {
        std::cout << "Failed to create image memory!" << std::endl;
    }

    return nullptr;
}

void vkImage::transitionImageLayout(ImageLayoutTransitionJob job) {
    vkUtil::startJob(job.commandBuffer);

    vk::ImageSubresourceRange access;
    access.aspectMask = vk::ImageAspectFlagBits::eColor;
    access.baseMipLevel = 0;
    access.levelCount = 1;
    access.baseArrayLayer = 0;
    access.layerCount = job.arrayCount;

    vk::ImageMemoryBarrier barrier;
    barrier.oldLayout = job.oldLayout;
    barrier.newLayout = job.newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = job.image;
    barrier.subresourceRange = access;

    vk::PipelineStageFlags sourceStage, dstStage;
    if (job.oldLayout == vk::ImageLayout::eUndefined) {
        barrier.srcAccessMask = vk::AccessFlagBits::eNoneKHR;
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

        sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
        dstStage = vk::PipelineStageFlagBits::eTransfer;
    } else {
        barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
        barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

        sourceStage = vk::PipelineStageFlagBits::eTransfer;
        dstStage = vk::PipelineStageFlagBits::eFragmentShader;
    }

    job.commandBuffer.pipelineBarrier(sourceStage, dstStage,
                                      vk::DependencyFlags(), nullptr, nullptr,
                                      barrier);

    vkUtil::endJob(job.commandBuffer, job.queue);
}

void vkImage::copyBufferToImage(BufferImageCopyJob job) {
    vkUtil::startJob(job.commandBuffer);

    vk::BufferImageCopy copy;
    copy.bufferOffset = 0;
    copy.bufferRowLength = 0;
    copy.bufferImageHeight = 0;

    vk::ImageSubresourceLayers access;
    access.aspectMask = vk::ImageAspectFlagBits::eColor;
    access.mipLevel = 0;
    access.baseArrayLayer = 0;
    access.layerCount = job.arrayCount;
    copy.imageSubresource = access;

    copy.imageOffset = vk::Offset3D(0, 0, 0);
    copy.imageExtent = vk::Extent3D(job.width, job.height, 1);

    job.commandBuffer.copyBufferToImage(job.srcBuffer, job.dstImage,
                                        vk::ImageLayout::eTransferDstOptimal,
                                        copy);

    vkUtil::endJob(job.commandBuffer, job.queue);
}

vk::ImageView vkImage::makeImageView(vk::Device logicalDevice, vk::Image image,
                                     vk::Format format,
                                     vk::ImageAspectFlags aspectFlags,
                                     vk::ImageViewType type,
                                     uint32_t arrayCount) {
    vk::ImageViewCreateInfo createInfo = {};
    createInfo.image = image;
    createInfo.viewType = type;
    createInfo.components.r = vk::ComponentSwizzle::eIdentity;
    createInfo.components.g = vk::ComponentSwizzle::eIdentity;
    createInfo.components.b = vk::ComponentSwizzle::eIdentity;
    createInfo.components.a = vk::ComponentSwizzle::eIdentity;
    createInfo.subresourceRange.aspectMask = aspectFlags;
    createInfo.subresourceRange.baseMipLevel = 0;
    createInfo.subresourceRange.levelCount = 1;
    createInfo.subresourceRange.baseArrayLayer = 0;
    createInfo.subresourceRange.layerCount = arrayCount;
    createInfo.format = format;

    return logicalDevice.createImageView(createInfo);
}

vk::Format
vkImage::findSupportedFormat(vk::PhysicalDevice physicalDevice,
                             const std::vector<vk::Format> &candidates,
                             vk::ImageTiling tiling,
                             vk::FormatFeatureFlags features) {
    for (const vk::Format &format : candidates) {
        vk::FormatProperties props = physicalDevice.getFormatProperties(format);

        if (tiling == vk::ImageTiling::eLinear &&
            (props.linearTilingFeatures & features) == features) {
            return format;
        }

        if (tiling == vk::ImageTiling::eOptimal &&
            (props.optimalTilingFeatures & features) == features) {
            return format;
        }

        throw std::runtime_error("Unable to find suitable format");
    }

    throw std::runtime_error("Unable to find suitable format");
}

vkImage::Texture::Texture(TextureInputBundle inputBundle) {
    logicalDevice = inputBundle.logicalDevice;
    physicalDevice = inputBundle.physicalDevice;
    fileName = inputBundle.fileName;
    commandBuffer = inputBundle.commandBuffer;
    queue = inputBundle.queue;
    layout = inputBundle.layout;
    descriptorPool = inputBundle.descriptorPool;

    load();

    ImageInputBundle imgInput;
    imgInput.logicalDevice = logicalDevice;
    imgInput.physicalDevice = physicalDevice;
    imgInput.height = height;
    imgInput.width = width;
    imgInput.tiling = vk::ImageTiling::eOptimal;
    imgInput.usage =
        vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    imgInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    imgInput.arrayCount = 1;
    imgInput.format = vk::Format::eR8G8B8A8Unorm;
    image = makeImage(imgInput);
    imageMemory = makeImageMemory(imgInput, image);

    populate();
    free(pixels);
    makeView();
    makeSampler();
    makeDescriptorSet();
}

void vkImage::Texture::use(vk::CommandBuffer commandBuffer,
                           vk::PipelineLayout pipelineLayout) {
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute,
                                     pipelineLayout, 1, descriptorSet, nullptr);
}

vkImage::Texture::~Texture() {
    logicalDevice.freeMemory(imageMemory);
    logicalDevice.destroyImage(image);
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroySampler(sampler);
}

void vkImage::Texture::load() {
    pixels = stbi_load(fileName, &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cerr << "Failed to load: " << fileName << std::endl;
    }
}

void vkImage::Texture::populate() {
    vkUtil::BufferInputBundle input;
    input.logicalDevice = logicalDevice;
    input.physicalDevice = physicalDevice;
    input.memoryProps = vk::MemoryPropertyFlagBits::eHostCoherent |
                        vk::MemoryPropertyFlagBits::eHostVisible;
    input.usageFlags = vk::BufferUsageFlagBits::eTransferSrc;
    input.size = width * height * 4; // 4 bytes
    vkUtil::Buffer stagingBuffer = vkUtil::createBuffer(input);

    void *writeLoc =
        logicalDevice.mapMemory(stagingBuffer.deviceMemory, 0, input.size);
    memcpy(writeLoc, pixels, input.size);
    logicalDevice.unmapMemory(stagingBuffer.deviceMemory);

    ImageLayoutTransitionJob transitionJob;
    transitionJob.commandBuffer = commandBuffer;
    transitionJob.queue = queue;
    transitionJob.image = image;
    transitionJob.oldLayout = vk::ImageLayout::eUndefined;
    transitionJob.newLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.arrayCount = 1;
    transitionImageLayout(transitionJob);

    BufferImageCopyJob copyJob;
    copyJob.commandBuffer = commandBuffer;
    copyJob.queue = queue;
    copyJob.srcBuffer = stagingBuffer.buffer;
    copyJob.dstImage = image;
    copyJob.width = width;
    copyJob.height = height;
    copyJob.arrayCount = 1;
    copyBufferToImage(copyJob);

    transitionJob.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    transitionImageLayout(transitionJob);

    logicalDevice.freeMemory(stagingBuffer.deviceMemory);
    logicalDevice.destroyBuffer(stagingBuffer.buffer);
}

void vkImage::Texture::makeView() {
    imageView = makeImageView(logicalDevice, image, vk::Format::eR8G8B8A8Unorm,
                              vk::ImageAspectFlagBits::eColor,
                              vk::ImageViewType::e2D, 1);
}

void vkImage::Texture::makeSampler() {
    vk::SamplerCreateInfo createInfo;
    createInfo.flags = vk::SamplerCreateFlags();
    createInfo.minFilter = vk::Filter::eNearest;
    createInfo.magFilter = vk::Filter::eLinear;
    createInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
    createInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
    createInfo.addressModeW = vk::SamplerAddressMode::eRepeat;
    createInfo.anisotropyEnable = false;
    createInfo.maxAnisotropy = 1.0f;
    createInfo.borderColor = vk::BorderColor::eIntOpaqueBlack;
    createInfo.unnormalizedCoordinates = false;
    createInfo.compareEnable = false;
    createInfo.compareOp = vk::CompareOp::eAlways;
    createInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;
    createInfo.mipLodBias = 0.0f;
    createInfo.minLod = 0.0f;
    createInfo.maxLod = 0.0f;

    try {
        sampler = logicalDevice.createSampler(createInfo);
    } catch (vk::SystemError err) {
        std::cout << "Failed to create sampler!" << std::endl;
    }
}

void vkImage::Texture::makeDescriptorSet() {
    descriptorSet =
        vkInit::allocateDescriptorSet(logicalDevice, descriptorPool, layout);

    vk::DescriptorImageInfo imageDescriptor;
    imageDescriptor.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    imageDescriptor.imageView = imageView;
    imageDescriptor.sampler = sampler;

    vk::WriteDescriptorSet descWrite;
    descWrite.dstSet = descriptorSet;
    descWrite.dstBinding = 0;
    descWrite.dstArrayElement = 0;
    descWrite.descriptorType = vk::DescriptorType::eCombinedImageSampler;
    descWrite.descriptorCount = 1;
    descWrite.pImageInfo = &imageDescriptor;

    logicalDevice.updateDescriptorSets(descWrite, nullptr);
}
