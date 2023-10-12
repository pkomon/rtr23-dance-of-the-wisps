#include "cubemap.h"
#include "descriptor.h"
#include "memory.h"
#include "stb_image.h"

vkImage::CubeMap::CubeMap(TextureInputBundle inputBundle) {
    logicalDevice = inputBundle.logicalDevice;
    physicalDevice = inputBundle.physicalDevice;
    fileNames = inputBundle.fileNames;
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
    imgInput.arrayCount = fileNames.size(); // TODO hmm, Andrew hard-coded 6
    imgInput.tiling = vk::ImageTiling::eOptimal;
    imgInput.usage =
        vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    imgInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    imgInput.flags = vk::ImageCreateFlagBits::eCubeCompatible;

    image = make_image(imgInput);
    imageMemory = make_image_memory(imgInput, image);

    populate();

    for (int i = 0; i < pixels.size(); ++i) {
        free(pixels[i]);
    }

    make_view();
    make_sampler();
    make_descriptor_set();
}

void vkImage::CubeMap::use(vk::CommandBuffer commandBuffer,
                           vk::PipelineLayout pipelineLayout) {
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,
                                     pipelineLayout, 1, descriptorSet, nullptr);
}

vkImage::CubeMap::~CubeMap() {
    logicalDevice.freeMemory(imageMemory);
    logicalDevice.destroyImage(image);
    logicalDevice.destroyImageView(imageView);
    logicalDevice.destroySampler(sampler);
}

void vkImage::CubeMap::load() {
    pixels.reserve(fileNames.size());
    for (int i = 0; i < fileNames.size(); ++i) {
        pixels.push_back(stbi_load(fileNames[i], &width, &height, &channels,
                                   STBI_rgb_alpha));
        if (!pixels[i]) {
            std::cerr << "Failed to load: " << std::string(fileNames[i])
                      << std::endl;
        }
    }
}

void vkImage::CubeMap::populate() {
    BufferInput input;
    input.logicalDevice = logicalDevice;
    input.physicalDevice = physicalDevice;
    input.memoryProperties = vk::MemoryPropertyFlagBits::eHostCoherent |
                             vk::MemoryPropertyFlagBits::eHostVisible;
    input.usage = vk::BufferUsageFlagBits::eTransferSrc;
    size_t imgSize = width * height * 4; // 4 bytes
    input.size = imgSize * pixels.size();
    Buffer stagingBuffer = vkUtil::createBuffer(input);

    for (int i = 0; i < pixels.size(); ++i) {
        void *writeLoc = logicalDevice.mapMemory(stagingBuffer.bufferMemory,
                                                 i * imgSize, imgSize);
        memcpy(writeLoc, pixels[i], imgSize);
        logicalDevice.unmapMemory(stagingBuffer.bufferMemory);
        i++;
    }

    ImageLayoutTransitionJob transitionJob;
    transitionJob.commandBuffer = commandBuffer;
    transitionJob.queue = queue;
    transitionJob.image = image;
    transitionJob.oldLayout = vk::ImageLayout::eUndefined;
    transitionJob.newLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.arrayCount = fileNames.size();
    transition_image_layout(transitionJob);

    BufferImageCopyJob copyJob;
    copyJob.commandBuffer = commandBuffer;
    copyJob.queue = queue;
    copyJob.srcBuffer = stagingBuffer.vkBuffer;
    copyJob.dstImage = image;
    copyJob.width = width;
    copyJob.height = height;
    copyJob.arrayCount = fileNames.size();
    copy_buffer_to_image(copyJob);

    transitionJob.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    transitionJob.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    transition_image_layout(transitionJob);

    logicalDevice.freeMemory(stagingBuffer.bufferMemory);
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
}

void vkImage::CubeMap::make_view() {
    imageView =
        make_image_view(logicalDevice, image, vk::Format::eR8G8B8A8Unorm,
                        vk::ImageAspectFlagBits::eColor,
                        vk::ImageViewType::eCube, pixels.size());
}

void vkImage::CubeMap::make_sampler() {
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

void vkImage::CubeMap::make_descriptor_set() {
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
