#pragma once

#include "config.h"
#include "memory.h"

struct FinalizationData {
    vk::Device logicalDevice;
    vk::PhysicalDevice physicalDevice;
    vk::Queue queue;
    vk::CommandBuffer commandBuffer;
};

class VertexMenagerie {
public:
    VertexMenagerie();
    ~VertexMenagerie();

    void consume(MeshTypes type, std::vector<float> vertexData,
                 std::vector<uint32_t> indexData);
    void finalize(FinalizationData finalizationData);

    Buffer vertexBuffer;
    Buffer indexBuffer;
    std::unordered_map<MeshTypes, int> firstIndices;
    std::unordered_map<MeshTypes, int> indexCounts;

private:
    int indexOffset;
    vk::Device logicalDevice;
    std::vector<float> vertexData;
    std::vector<uint32_t> indexData;
};