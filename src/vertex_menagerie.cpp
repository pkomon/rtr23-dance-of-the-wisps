#include "vertex_menagerie.h"

VertexMenagerie::VertexMenagerie() { indexOffset = 0; }

VertexMenagerie::~VertexMenagerie() {
    logicalDevice.destroyBuffer(vertexBuffer.vkBuffer);
    logicalDevice.freeMemory(vertexBuffer.bufferMemory);
    logicalDevice.destroyBuffer(indexBuffer.vkBuffer);
    logicalDevice.freeMemory(indexBuffer.bufferMemory);
}

void VertexMenagerie::consume(MeshTypes type, std::vector<float> vertexData,
                              std::vector<uint32_t> indexData) {

    int vertexCount =
        static_cast<int>(vertexData.size() / 11); // x y z r g b u v nx ny nz
    int indexCount = static_cast<int>(indexData.size());
    int lastIndex = static_cast<int>(this->indexData.size());

    firstIndices.insert(std::make_pair(type, lastIndex));
    indexCounts.insert(std::make_pair(type, indexCount));

    for (float attribute : vertexData) {
        this->vertexData.push_back(attribute);
    }
    for (uint32_t index : indexData) {
        this->indexData.push_back(index + indexOffset);
    }

    indexOffset += vertexCount;
}

void VertexMenagerie::finalize(FinalizationData finalizationData) {
    this->logicalDevice = finalizationData.logicalDevice;

    // make a staging buffer for vertices
    BufferInput bufferInput;
    bufferInput.logicalDevice = finalizationData.logicalDevice;
    bufferInput.physicalDevice = finalizationData.physicalDevice;
    bufferInput.size = sizeof(float) * vertexData.size();
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferSrc;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
                                   vk::MemoryPropertyFlagBits::eHostCoherent;

    // temporary for vertex data transfer
    Buffer stagingBuffer = vkUtil::createBuffer(bufferInput);
    void *memoryLocation = logicalDevice.mapMemory(stagingBuffer.bufferMemory,
                                                   0, bufferInput.size);
    memcpy(memoryLocation, vertexData.data(), bufferInput.size);
    logicalDevice.unmapMemory(stagingBuffer.bufferMemory);

    // high performance vertex buffer
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferDst |
                        vk::BufferUsageFlagBits::eVertexBuffer;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    vertexBuffer = vkUtil::createBuffer(bufferInput);

    // fill the vertex buffer
    vkUtil::copyBuffer(stagingBuffer, vertexBuffer, bufferInput.size,
                       finalizationData.queue, finalizationData.commandBuffer);

    // destroy staging buffer
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
    logicalDevice.freeMemory(stagingBuffer.bufferMemory);

    // make a staging buffer for vertex indices
    bufferInput.size = sizeof(uint32_t) * indexData.size();
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferSrc;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
                                   vk::MemoryPropertyFlagBits::eHostCoherent;

    // temporary for vertex indices transfer
    stagingBuffer = vkUtil::createBuffer(bufferInput);
    memoryLocation = logicalDevice.mapMemory(stagingBuffer.bufferMemory, 0,
                                             bufferInput.size);
    memcpy(memoryLocation, indexData.data(), bufferInput.size);
    logicalDevice.unmapMemory(stagingBuffer.bufferMemory);

    // high performance vertex indices buffer
    bufferInput.usage = vk::BufferUsageFlagBits::eTransferDst |
                        vk::BufferUsageFlagBits::eIndexBuffer;
    bufferInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    indexBuffer = vkUtil::createBuffer(bufferInput);

    // fill the vertex index buffer
    vkUtil::copyBuffer(stagingBuffer, indexBuffer, bufferInput.size,
                       finalizationData.queue, finalizationData.commandBuffer);

    // destroy staging buffer
    logicalDevice.destroyBuffer(stagingBuffer.vkBuffer);
    logicalDevice.freeMemory(stagingBuffer.bufferMemory);

    vertexData.clear();
}
