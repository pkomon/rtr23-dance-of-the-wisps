#include "triangle_mesh.h"

TriangleMesh::TriangleMesh(vk::Device logicalDevice,
                           vk::PhysicalDevice physicalDevice) {
    this->logicalDevice = logicalDevice;

    // x y r g b (i.e. position 2 floats, color 3 floats)
    std::vector<float> vertices = {{0.0f, -0.05f, 0.0f, 1.0f, 0.0f, 0.05f,
                                    0.05f, 0.0f, 1.0f, 0.0f, -0.05f, 0.05f,
                                    0.0f, 1.0f, 0.0f}};

    BufferInput inputBundle;
    inputBundle.logicalDevice = logicalDevice;
    inputBundle.physicalDevice = physicalDevice;
    inputBundle.size = sizeof(float) * vertices.size();
    inputBundle.usage = vk::BufferUsageFlagBits::eVertexBuffer;

    vertexBuffer = vkUtil::createBuffer(inputBundle);

    // send data to the vertex buffer
    void *memoryLoc =
        logicalDevice.mapMemory(vertexBuffer.bufferMemory, 0, inputBundle.size);
    memcpy(memoryLoc, vertices.data(), inputBundle.size);
    logicalDevice.unmapMemory(vertexBuffer.bufferMemory);
}

TriangleMesh::~TriangleMesh() {
    logicalDevice.destroyBuffer(vertexBuffer.vkBuffer);
    logicalDevice.freeMemory(vertexBuffer.bufferMemory);
}
