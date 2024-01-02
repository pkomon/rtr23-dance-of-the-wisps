#include "buffer.h"

void vkUtil::Buffer::createResources(vk::Device logicalDevice) {
    writeLocation = logicalDevice.mapMemory(deviceMemory, 0, size);
    descriptor.buffer = buffer;
    descriptor.offset = 0;
    descriptor.range = size;
}

void vkUtil::Buffer::copyMemory(const void *data, size_t size) {
    memcpy(writeLocation, data, size);
}

void vkUtil::Buffer::destroy(vk::Device logicalDevice) {
    logicalDevice.unmapMemory(deviceMemory);
    logicalDevice.freeMemory(deviceMemory);
    logicalDevice.destroyBuffer(buffer);
}
