#pragma once

#include "config.h"

namespace vkInit {
    struct ComputePipelineOutBundle {
        vk::PipelineLayout layout;
        vk::Pipeline pipeline;
    };

    class ComputePipelineBuilder {
    public:
        ComputePipelineBuilder(vk::Device device);
        ~ComputePipelineBuilder();

        void reset();
        void specifyComputeShader(const std::string &fileName);
        ComputePipelineOutBundle build();
        void addDescriptorSetLayout(vk::DescriptorSetLayout descSetLayout);
        void resetDescriptorSetLayouts();

    private:
        vk::Device device;
        vk::ComputePipelineCreateInfo pipelineInfo = {};
        vk::ShaderModule computeShader = nullptr;
        vk::PipelineShaderStageCreateInfo shaderInfo;
        std::vector<vk::DescriptorSetLayout> descSetLayouts;

        void resetShaderModules();
        vk::PipelineShaderStageCreateInfo
        makeShaderInfo(const vk::ShaderModule& shaderModule,
                       const vk::ShaderStageFlagBits &shaderFlags);
        vk::PipelineLayout makePipelineLayout();
    };

}
