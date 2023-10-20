#include "compute_pipeline.h"
#include "shaders.h"

vkInit::ComputePipelineBuilder::ComputePipelineBuilder(vk::Device device) {
    this->device = device;
    reset();

    pipelineInfo.basePipelineHandle = nullptr;
}

vkInit::ComputePipelineBuilder::~ComputePipelineBuilder() { reset(); }

void vkInit::ComputePipelineBuilder::reset() {
    pipelineInfo.flags = vk::PipelineCreateFlags();
    resetShaderModules();
    resetDescriptorSetLayouts();
}

void vkInit::ComputePipelineBuilder::specifyComputeShader(
    const std::string &fileName) {
    if (computeShader) {
        device.destroyShaderModule(computeShader);
        computeShader = nullptr;
    }

    std::cout << "Creating computer shader module..." << std::endl;
    computeShader = vkUtil::createModule(fileName, device);
    shaderInfo =
        makeShaderInfo(computeShader, vk::ShaderStageFlagBits::eCompute);
}

vkInit::ComputePipelineOutBundle vkInit::ComputePipelineBuilder::build() {
    pipelineInfo.stage = shaderInfo;

    std::cout << "Creating compute pipeline layout." << std::endl;
    vk::PipelineLayout pipelineLayout = makePipelineLayout();
    pipelineInfo.layout = pipelineLayout;

    std::cout << "Creating compute pipeline." << std::endl;
    vk::Pipeline computePipeline;
    try {
        computePipeline =
            (device.createComputePipeline(nullptr, pipelineInfo)).value;
    } catch (vk::SystemError err) {
        throw std::runtime_error("Failed to create compute pipeline!");
    }

    ComputePipelineOutBundle result;
    result.layout = pipelineLayout;
    result.pipeline = computePipeline;

    return result;
}

void vkInit::ComputePipelineBuilder::addDescriptorSetLayout(
    vk::DescriptorSetLayout descSetLayout) {
    descSetLayouts.push_back(descSetLayout);
}

void vkInit::ComputePipelineBuilder::resetDescriptorSetLayouts() {
    descSetLayouts.clear();
}

void vkInit::ComputePipelineBuilder::resetShaderModules() {
    if (computeShader) {
        device.destroyShaderModule(computeShader);
        computeShader = nullptr;
    }
}

vk::PipelineShaderStageCreateInfo
vkInit::ComputePipelineBuilder::makeShaderInfo(
    const vk::ShaderModule &shaderModule,
    const vk::ShaderStageFlagBits &shaderFlags) {
    vk::PipelineShaderStageCreateInfo shaderInfo = {};
    shaderInfo.flags = vk::PipelineShaderStageCreateFlags();
    shaderInfo.stage = shaderFlags;
    shaderInfo.module = shaderModule;
    shaderInfo.pName = "main";

    return shaderInfo;
}

vk::PipelineLayout vkInit::ComputePipelineBuilder::makePipelineLayout() {
    vk::PipelineLayoutCreateInfo layoutInfo;
    layoutInfo.flags = vk::PipelineLayoutCreateFlags();
    layoutInfo.setLayoutCount = descSetLayouts.size();
    layoutInfo.pSetLayouts = descSetLayouts.data();
    layoutInfo.pushConstantRangeCount = 0;

    try {
        return device.createPipelineLayout(layoutInfo);
    } catch (vk::SystemError err) {
        throw std::runtime_error("Failed to create compute pipeline layout!");
    }
}
