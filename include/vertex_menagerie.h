#pragma once

#include "config.h"
#include "memory.h"

class VertexMenagerie {
public:
    VertexMenagerie();
    ~VertexMenagerie();

    void consume(MeshTypes type, std::vector<float> vertexData);
    void finalize(vk::Device logicalDevice, vk::PhysicalDevice physicalDevice);

    Buffer vertexBuffer;
    std::unordered_map<MeshTypes, int> offsets;
    std::unordered_map<MeshTypes, int> sizes;

private:
    int offset;
    vk::Device logicalDevice;
    std::vector<float> vertexData;
};