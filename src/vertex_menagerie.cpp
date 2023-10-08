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
    int vertexCount = static_cast<int>(vertexData.size() / 5);

    offsets.insert(std::make_pair(type, offset));
    sizes.insert(std::make_pair(type, vertexCount));

    offset += vertexCount;
}

void VertexMenagerie::finalize(vk::Device logicalDevice,
                               vk::PhysicalDevice physicalDevice) {
    this->logicalDevice = logicalDevice;

    BufferInput bufferInput;
    bufferInput.logicalDevice = logicalDevice;
    bufferInput.physicalDevice = physicalDevice;
    bufferInput.size = sizeof(float) * vertexData.size();
    bufferInput.usage = vk::BufferUsageFlagBits::eVertexBuffer;

    vertexBuffer = vkUtil::createBuffer(bufferInput);

    void *memoryLocation =
        logicalDevice.mapMemory(vertexBuffer.bufferMemory, 0, bufferInput.size);
    memcpy(memoryLocation, vertexData.data(), bufferInput.size);
    logicalDevice.unmapMemory(vertexBuffer.bufferMemory);
}
