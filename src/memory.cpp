#include "memory.h"

Buffer vkUtil::createBuffer(BufferInput input) {
    vk::BufferCreateInfo bufferInfo;
    bufferInfo.flags = vk::BufferCreateFlags();
    bufferInfo.size = input.size;
    bufferInfo.usage = input.usage;
    bufferInfo.sharingMode = vk::SharingMode::eExclusive;

    Buffer buffer;
    buffer.vkBuffer = input.logicalDevice.createBuffer(bufferInfo);
    allocatedBufferMemory(buffer, input);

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

void vkUtil::allocatedBufferMemory(Buffer &buffer, const BufferInput &input) {
    vk::MemoryRequirements memoryRequirements =
        input.logicalDevice.getBufferMemoryRequirements(buffer.vkBuffer);

    vk::MemoryAllocateInfo allocInfo;
    allocInfo.allocationSize = memoryRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryTypeIndex(
        input.physicalDevice, memoryRequirements.memoryTypeBits,
        vk::MemoryPropertyFlagBits::eHostVisible |
            vk::MemoryPropertyFlagBits::eHostCoherent);

    buffer.bufferMemory = input.logicalDevice.allocateMemory(allocInfo);
    input.logicalDevice.bindBufferMemory(buffer.vkBuffer, buffer.bufferMemory,
                                         0);
}
