#include "vertex_menagerie.h"

VertexMenagerie::VertexMenagerie() { offset = 0; }

VertexMenagerie::~VertexMenagerie() {
    logicalDevice.destroyBuffer(vertexBuffer.vkBuffer);
    logicalDevice.freeMemory(vertexBuffer.bufferMemory);
}

void VertexMenagerie::consume(MeshTypes type, std::vector<float> vertexData) {
    for (float attribute : vertexData) {
        this->vertexData.push_back(attribute);
    }
    int vertexCount = static_cast<int>(vertexData.size() / 7); // x y r g b u v

    offsets.insert(std::make_pair(type, offset));
    sizes.insert(std::make_pair(type, vertexCount));

    offset += vertexCount;
}

void VertexMenagerie::finalize(FinalizationData finalizationData) {
    this->logicalDevice = finalizationData.logicalDevice;

    BufferInput bufferInput;
    bufferInput.logicalDevice = finalizationData.logicalDevice;
    bufferInput.physicalDevice = finalizationData.physicalDevice;
    bufferInput.size = sizeof(float) * vertexData.size();
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferSrc;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
                                   vk::MemoryPropertyFlagBits::eHostCoherent;

    // temporary for data transfer
    Buffer stagingBuffer = vkUtil::createBuffer(bufferInput);
    void *memoryLocation = logicalDevice.mapMemory(stagingBuffer.bufferMemory,
                                                   0, bufferInput.size);
    memcpy(memoryLocation, vertexData.data(), bufferInput.size);
    logicalDevice.unmapMemory(stagingBuffer.bufferMemory);

    // high performance buffer
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferDst |
                        vk::BufferUsageFlagBits::eVertexBuffer;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    vertexBuffer = vkUtil::createBuffer(bufferInput);
    vkUtil::copyBuffer(stagingBuffer, vertexBuffer, bufferInput.size,
                       finalizationData.queue, finalizationData.commandBuffer);
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
    logicalDevice.freeMemory(stagingBuffer.bufferMemory);
}
