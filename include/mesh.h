#pragma once

#include "config.h"

namespace vkMesh {

    vk::VertexInputBindingDescription getVertexInputBindingDescription() {
        vk::VertexInputBindingDescription bindingDesc;
        bindingDesc.binding = 0;
        bindingDesc.stride = 11 * sizeof(float); // x y z r g b u v nx ny nz
        bindingDesc.inputRate = vk::VertexInputRate::eVertex;

        return bindingDesc;
    }

    std::vector<vk::VertexInputAttributeDescription>
    getVertexInputAttributeDescription() {
        std::vector<vk::VertexInputAttributeDescription> attributes;

        
        vk::VertexInputAttributeDescription dummyDesc;
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);

        // Position
        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = vk::Format::eR32G32B32Sfloat;
        attributes[0].offset = 0;

        // Color
        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = vk::Format::eR32G32B32Sfloat;
        // remember: first three floats are for position
        attributes[1].offset = 3 * sizeof(float);

        // TextureCoord
        attributes[2].binding = 0;
        attributes[2].location = 2;
        attributes[2].format = vk::Format::eR32G32Sfloat;
        attributes[2].offset = 6 * sizeof(float);

        // Normals
        attributes[3].binding = 0;
        attributes[3].location = 3;
        attributes[3].format = vk::Format::eR32G32B32Sfloat;
        attributes[3].offset = 8 * sizeof(float);

        return attributes;
    }
}