#include "memory.h"
#include "single_time_commands.h"

vkUtil::Buffer vkUtil::createBuffer(BufferInputBundle input) {
    vk::BufferCreateInfo bufferInfo;
    bufferInfo.flags = vk::BufferCreateFlags();
    bufferInfo.size = input.size;
    bufferInfo.usage = input.usageFlags;
    bufferInfo.sharingMode = vk::SharingMode::eExclusive;

    vkUtil::Buffer buffer;
    buffer.buffer = input.logicalDevice.createBuffer(bufferInfo);
    allocatedBufferMemory(buffer, input);
    buffer.size = input.size;

    return buffer;
}

uint32_t vkUtil::findMemoryTypeIndex(vk::PhysicalDevice physicalDevice,
                                     uint32_t supportedMemoryIndices,
                                     vk::MemoryPropertyFlags requestedProps) {
    vk::PhysicalDeviceMemoryProperties memoryProps =
        physicalDevice.getMemoryProperties();

    for (uint32_t i = 0; i < memoryProps.memoryTypeCount; i++) {
        bool supported{static_cast<bool>(supportedMemoryIndices & (1 << i))};

        bool sufficient{(memoryProps.memoryTypes[i].propertyFlags &
                         requestedProps) == requestedProps};

        if (supported && sufficient) {
            return i;
        }
    }

    return 0;
}

void vkUtil::allocatedBufferMemory(vkUtil::Buffer &buffer,
                                   const BufferInputBundle &input) {
    vk::MemoryRequirements memoryRequirements =
        input.logicalDevice.getBufferMemoryRequirements(buffer.buffer);

    vk::MemoryAllocateInfo allocInfo;
    allocInfo.allocationSize = memoryRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryTypeIndex(
        input.physicalDevice, memoryRequirements.memoryTypeBits,
        input.memoryProps);

    buffer.deviceMemory = input.logicalDevice.allocateMemory(allocInfo);
    input.logicalDevice.bindBufferMemory(buffer.buffer, buffer.deviceMemory, 0);
}

void vkUtil::copyBuffer(vkUtil::Buffer &srcBuffer, vkUtil::Buffer &dstBuffer,
                        vk::DeviceSize size, vk::Queue queue,
                        vk::CommandBuffer commandBuffer) {
    startJob(commandBuffer);

    vk::BufferCopy copyRegion;
    copyRegion.srcOffset = 0;
    copyRegion.dstOffset = 0;
    copyRegion.size = size;
    commandBuffer.copyBuffer(srcBuffer.buffer, dstBuffer.buffer, 1,
                             &copyRegion);

    endJob(commandBuffer, queue);
}
