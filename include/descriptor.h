#pragma once

#include "config.h"

namespace vkInit {

    struct DescriptorSetLayoutData {
        int count;
        std::vector<int> indices;
        std::vector<vk::DescriptorType> types;
        std::vector<int> counts;
        std::vector<vk::ShaderStageFlags> stages;
    };

    vk::DescriptorSetLayout
    make_descriptor_set_layout(vk::Device device,
                               const DescriptorSetLayoutData &bindings,
                               bool debug) {
        std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
        layoutBindings.reserve(bindings.count);

        for (int i = 0; i < bindings.count; i++) {
            vk::DescriptorSetLayoutBinding layoutBinding;
            layoutBinding.binding = bindings.indices[i];
            layoutBinding.descriptorType = bindings.types[i];
            layoutBinding.descriptorCount = bindings.counts[i];
            layoutBinding.stageFlags = bindings.stages[i];
            layoutBindings.push_back(layoutBinding);
        }

        vk::DescriptorSetLayoutCreateInfo layoutInfo;
        layoutInfo.flags = vk::DescriptorSetLayoutCreateFlagBits();
        layoutInfo.bindingCount = bindings.count;
        layoutInfo.pBindings = layoutBindings.data();

        try {
            return device.createDescriptorSetLayout(layoutInfo);
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create descriptor set layout!"
                          << std::endl;
            }
        }

        return nullptr;
    }

    vk::DescriptorPool
    make_descriptor_pool(vk::Device device, uint32_t size,
                         const DescriptorSetLayoutData &bindings, bool debug) {
        std::vector<vk::DescriptorPoolSize> poolSizes;

        for (int i = 0; i < bindings.count; i++) {
            vk::DescriptorPoolSize poolSize;
            poolSize.type = bindings.types[i];
            poolSize.descriptorCount = size;
            poolSizes.push_back(poolSize);
        }

        vk::DescriptorPoolCreateInfo poolInfo;
        poolInfo.flags = vk::DescriptorPoolCreateFlags();
        poolInfo.maxSets = size;
        poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
        poolInfo.pPoolSizes = poolSizes.data();

        try {
            return device.createDescriptorPool(poolInfo);
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create descriptor pool!" << std::endl;
            }
        }

        return nullptr;
    }

    vk::DescriptorSet allocate_descriptor_set(vk::Device device,
                                              vk::DescriptorPool descriptorPool,
                                              vk::DescriptorSetLayout layout,
                                              bool debug) {
        vk::DescriptorSetAllocateInfo allocInfo;
        allocInfo.descriptorPool = descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &layout;

        try {
            return device.allocateDescriptorSets(allocInfo)[0];
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to allocate descriptor sets!" << std::endl;
            }
        }

        return nullptr;
    }

}
