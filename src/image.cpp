#include "image.h"
#define STB_IMAGE_IMPLEMENTATION
#include "descriptor.h"
#include "memory.h"
#include "single_time_commands.h"
#include "stb_image.h"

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
    imgInput.format = vk::Format::eR8G8B8A8Unorm;
    imgInput.tiling = vk::ImageTiling::eOptimal;
    imgInput.usage =
        vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    imgInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    image = make_image(imgInput);
    imageMemory = make_image_memory(imgInput, image);

    populate();
    free(pixels);
    make_view();
    make_sampler();
    make_descriptor_set();
}

void vkImage::Texture::use(vk::CommandBuffer commandBuffer,
                           vk::PipelineLayout pipelineLayout) {
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,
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
        std::cerr << "Failed to load: " << std::string(fileName) << std::endl;
    }
}

void vkImage::Texture::populate() {
    BufferInput input;
    input.logicalDevice = logicalDevice;
    input.physicalDevice = physicalDevice;
    input.memoryProperties = vk::MemoryPropertyFlagBits::eHostCoherent |
                             vk::MemoryPropertyFlagBits::eHostVisible;
    input.usage = vk::BufferUsageFlagBits::eTransferSrc;
    input.size = width * height * 4; // 4 bytes
    Buffer stagingBuffer = vkUtil::createBuffer(input);

    void *writeLoc =
        logicalDevice.mapMemory(stagingBuffer.bufferMemory, 0, input.size);
    memcpy(writeLoc, pixels, input.size);
    logicalDevice.unmapMemory(stagingBuffer.bufferMemory);

    ImageLayoutTransitionJob transitionJob;
    transitionJob.commandBuffer = commandBuffer;
    transitionJob.queue = queue;
    transitionJob.image = image;
    transitionJob.oldLayout = vk::ImageLayout::eUndefined;
    transitionJob.newLayout = vk::ImageLayout::eTransferDstOptimal;
    transition_image_layout(transitionJob);

    BufferImageCopyJob copyJob;
    copyJob.commandBuffer = commandBuffer;
    copyJob.queue = queue;
    copyJob.srcBuffer = stagingBuffer.vkBuffer;
    copyJob.dstImage = image;
    copyJob.width = width;
    copyJob.height = height;
    copy_buffer_to_image(copyJob);

    transitionJob.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    transition_image_layout(transitionJob);

    logicalDevice.freeMemory(stagingBuffer.bufferMemory);
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
}

void vkImage::Texture::make_view() {
    imageView =
        make_image_view(logicalDevice, image, vk::Format::eR8G8B8A8Unorm,
                        vk::ImageAspectFlagBits::eColor);
}

void vkImage::Texture::make_sampler() {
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

void vkImage::Texture::make_descriptor_set() {
    descriptorSet =
        vkInit::allocate_descriptor_set(logicalDevice, descriptorPool, layout);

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

vk::Image vkImage::make_image(ImageInputBundle input) {

    vk::ImageCreateInfo imageInfo;
    imageInfo.flags = vk::ImageCreateFlagBits();
    imageInfo.imageType = vk::ImageType::e2D;
    imageInfo.extent = vk::Extent3D(input.width, input.height, 1);
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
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

vk::DeviceMemory vkImage::make_image_memory(ImageInputBundle input,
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

void vkImage::transition_image_layout(ImageLayoutTransitionJob job) {
    vkUtil::start_job(job.commandBuffer);

    vk::ImageSubresourceRange access;
    access.aspectMask = vk::ImageAspectFlagBits::eColor;
    access.baseMipLevel = 0;
    access.levelCount = 1;
    access.baseArrayLayer = 0;
    access.layerCount = 1;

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

    vkUtil::end_job(job.commandBuffer, job.queue);
}

void vkImage::copy_buffer_to_image(BufferImageCopyJob job) {
    vkUtil::start_job(job.commandBuffer);

    vk::BufferImageCopy copy;
    copy.bufferOffset = 0;
    copy.bufferRowLength = 0;
    copy.bufferImageHeight = 0;

    vk::ImageSubresourceLayers access;
    access.aspectMask = vk::ImageAspectFlagBits::eColor;
    access.mipLevel = 0;
    access.baseArrayLayer = 0;
    access.layerCount = 1;
    copy.imageSubresource = access;

    copy.imageOffset = vk::Offset3D(0, 0, 0);
    copy.imageExtent = vk::Extent3D(job.width, job.height, 1);

    job.commandBuffer.copyBufferToImage(job.srcBuffer, job.dstImage,
                                        vk::ImageLayout::eTransferDstOptimal,
                                        copy);

    vkUtil::end_job(job.commandBuffer, job.queue);
}

vk::ImageView vkImage::make_image_view(vk::Device logicalDevice,
                                       vk::Image image, vk::Format format,
                                       vk::ImageAspectFlags aspectFlags) {
    vk::ImageViewCreateInfo createInfo = {};
    createInfo.image = image;
    createInfo.viewType = vk::ImageViewType::e2D;
    createInfo.components.r = vk::ComponentSwizzle::eIdentity;
    createInfo.components.g = vk::ComponentSwizzle::eIdentity;
    createInfo.components.b = vk::ComponentSwizzle::eIdentity;
    createInfo.components.a = vk::ComponentSwizzle::eIdentity;
    createInfo.subresourceRange.aspectMask = aspectFlags;
    createInfo.subresourceRange.baseMipLevel = 0;
    createInfo.subresourceRange.levelCount = 1;
    createInfo.subresourceRange.baseArrayLayer = 0;
    createInfo.subresourceRange.layerCount = 1;
    createInfo.format = format;

    return logicalDevice.createImageView(createInfo);
}

vk::Format
vkImage::find_supported_format(vk::PhysicalDevice physicalDevice,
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
