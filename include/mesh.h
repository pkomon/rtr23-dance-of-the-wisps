#pragma once

#include "config.h"

namespace vkMesh {

    vk::VertexInputBindingDescription getVertexInputBindingDescription() {
        vk::VertexInputBindingDescription bindingDesc;
        bindingDesc.binding = 0;
        bindingDesc.stride = 5 * sizeof(float); // x y r g b
        bindingDesc.inputRate = vk::VertexInputRate::eVertex;

        return bindingDesc;
    }

    std::array<vk::VertexInputAttributeDescription, 2>
    getVertexInputAttributeDescription() {
        std::array<vk::VertexInputAttributeDescription, 2> attributes;

        // Position
        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = vk::Format::eR32G32Sfloat;
        attributes[0].offset = 0;

        // Color
        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = vk::Format::eR32G32B32Sfloat;
        // remember: first two floats are for position
        attributes[1].offset = 2 * sizeof(float);

        return attributes;
    }
}