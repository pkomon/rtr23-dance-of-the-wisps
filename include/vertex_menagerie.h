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

    void consume(MeshTypes type, std::vector<float> vertexData);
    void finalize(FinalizationData finalizationData);

    Buffer vertexBuffer;
    std::unordered_map<MeshTypes, int> offsets;
    std::unordered_map<MeshTypes, int> sizes;

private:
    int offset;
    vk::Device logicalDevice;
    std::vector<float> vertexData;
};