#include "texture.h"
#include "descriptor.h"
#include "memory.h"
#include "stb_image.h"

void vkImage::Texture::load(TextureInputBundle inputBundle) {
    logicalDevice = inputBundle.logicalDevice;
    physicalDevice = inputBundle.physicalDevice;
    fileName = inputBundle.fileNames[0];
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
    imgInput.arrayCount = 1;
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
    transitionJob.arrayCount = 1;
    transition_image_layout(transitionJob);

    BufferImageCopyJob copyJob;
    copyJob.commandBuffer = commandBuffer;
    copyJob.queue = queue;
    copyJob.srcBuffer = stagingBuffer.vkBuffer;
    copyJob.dstImage = image;
    copyJob.width = width;
    copyJob.height = height;
    copyJob.arrayCount = 1;
    copy_buffer_to_image(copyJob);

    transitionJob.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    transition_image_layout(transitionJob);

    logicalDevice.freeMemory(stagingBuffer.bufferMemory);
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
}

void vkImage::Texture::make_view() {
    imageView = make_image_view(
        logicalDevice, image, vk::Format::eR8G8B8A8Unorm,
        vk::ImageAspectFlagBits::eColor, vk::ImageViewType::e2D, 1);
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
