#pragma once

#include "config.h"
#include "mesh.h"
#include "render_structs.h"
#include "shaders.h"

namespace vkInit {
    struct GraphicsPipelineInBundle {
        vk::Device device;
        std::string vertexFilePath;
        std::string fragmentFilePath;
        vk::Extent2D swapchainExtent;
        vk::Format swapchainImageFormat, depthFormat;
        std::vector<vk::DescriptorSetLayout> descriptorSetLayouts;
    };

    struct GraphicsPipelineOutBundle {
        vk::PipelineLayout layout;
        vk::RenderPass renderPass;
        vk::Pipeline pipeline;
    };

    vk::PipelineLayout make_pipeline_layout(
        vk::Device device,
        std::vector<vk::DescriptorSetLayout> descriptorSetLayouts, bool debug) {
        vk::PipelineLayoutCreateInfo layoutInfo;
        layoutInfo.flags = vk::PipelineLayoutCreateFlags();

        layoutInfo.setLayoutCount =
            static_cast<uint32_t>(descriptorSetLayouts.size());
        layoutInfo.pSetLayouts = descriptorSetLayouts.data();

        layoutInfo.pushConstantRangeCount = 0;

        try {
            return device.createPipelineLayout(layoutInfo);
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create pipeline layout!" << std::endl;
            }
        }

        return nullptr;
    }

    vk::RenderPass make_renderpass(vk::Device device,
                                   vk::Format swapchainImageFormat,
                                   vk::Format depthFormat, bool debug) {
        std::vector<vk::AttachmentDescription> attachments;
        std::vector<vk::AttachmentReference> attachmentRefs;

        // color attachment
        vk::AttachmentDescription colorAttachment = {};
        colorAttachment.flags = vk::AttachmentDescriptionFlags();
        colorAttachment.format = swapchainImageFormat;
        colorAttachment.samples = vk::SampleCountFlagBits::e1;
        colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        colorAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        colorAttachment.initialLayout = vk::ImageLayout::eUndefined;
        colorAttachment.finalLayout = vk::ImageLayout::ePresentSrcKHR;
        attachments.push_back(colorAttachment);

        // color attachment ref
        vk::AttachmentReference colorAttachmentRef = {};
        colorAttachmentRef.attachment = 0;
        colorAttachmentRef.layout = vk::ImageLayout::eColorAttachmentOptimal;
        attachmentRefs.push_back(colorAttachmentRef);

        // depth attachment
        vk::AttachmentDescription depthAttachment = {};
        depthAttachment.flags = vk::AttachmentDescriptionFlags();
        depthAttachment.format = depthFormat;
        depthAttachment.samples = vk::SampleCountFlagBits::e1;
        depthAttachment.loadOp = vk::AttachmentLoadOp::eClear;
        depthAttachment.storeOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        depthAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachment.initialLayout = vk::ImageLayout::eUndefined;
        depthAttachment.finalLayout =
            vk::ImageLayout::eDepthStencilAttachmentOptimal;
        attachments.push_back(depthAttachment);

        // depth attachment ref
        vk::AttachmentReference depthAttachmentRef = {};
        depthAttachmentRef.attachment = 1;
        depthAttachmentRef.layout =
            vk::ImageLayout::eDepthStencilAttachmentOptimal;
        attachmentRefs.push_back(depthAttachmentRef);

        vk::SubpassDescription subPass = {};
        subPass.flags = vk::SubpassDescriptionFlags();
        subPass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
        subPass.colorAttachmentCount = 1;
        subPass.pColorAttachments = &attachmentRefs[0];
        subPass.pDepthStencilAttachment = &attachmentRefs[1];

        vk::RenderPassCreateInfo renderPassInfo = {};
        renderPassInfo.flags = vk::RenderPassCreateFlags();
        renderPassInfo.attachmentCount = attachments.size();
        renderPassInfo.pAttachments = attachments.data();
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &subPass;

        try {
            return device.createRenderPass(renderPassInfo);
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create render pass!" << std::endl;
            }
        }

        return nullptr;
    }

    GraphicsPipelineOutBundle
    make_graphics_pipeline(GraphicsPipelineInBundle specification, bool debug) {

        vk::GraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.flags = vk::PipelineCreateFlags();

        std::vector<vk::PipelineShaderStageCreateInfo> shadersStages;

        // 1. Vertex Input
        // what are the buffers and attributes
        vk::VertexInputBindingDescription bindingDesc =
            vkMesh::getVertexInputBindingDescription();
        std::vector<vk::VertexInputAttributeDescription> attribDescs =
            vkMesh::getVertexInputAttributeDescription();
        vk::PipelineVertexInputStateCreateInfo vertexInputInfo = {};
        vertexInputInfo.flags = vk::PipelineVertexInputStateCreateFlags();
        vertexInputInfo.vertexBindingDescriptionCount = 1;
        vertexInputInfo.pVertexBindingDescriptions = &bindingDesc;
        vertexInputInfo.vertexAttributeDescriptionCount =
            static_cast<uint32_t>(attribDescs.size());
        vertexInputInfo.pVertexAttributeDescriptions = attribDescs.data();
        pipelineInfo.pVertexInputState = &vertexInputInfo;

        // 2. Input Assembly
        // what sort of shapes, how are we going to partition into shapes
        vk::PipelineInputAssemblyStateCreateInfo inputAssemblyInfo = {};
        inputAssemblyInfo.flags = vk::PipelineInputAssemblyStateCreateFlags();
        inputAssemblyInfo.topology = vk::PrimitiveTopology::eTriangleList;
        pipelineInfo.pInputAssemblyState = &inputAssemblyInfo;

        // 3. Vertex Shader
        if (debug) {
            std::cout << "Create vertex shader module." << std::endl;
        }
        vk::ShaderModule vertexShader = vkUtil::createModule(
            specification.vertexFilePath, specification.device, debug);
        vk::PipelineShaderStageCreateInfo vertexShaderInfo = {};
        vertexShaderInfo.flags = vk::PipelineShaderStageCreateFlags();
        vertexShaderInfo.stage = vk::ShaderStageFlagBits::eVertex;
        vertexShaderInfo.module = vertexShader;
        vertexShaderInfo.pName = "main";
        shadersStages.push_back(vertexShaderInfo);

        // 4. Viewport and Scissor
        vk::Viewport viewport = {};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = specification.swapchainExtent.width;
        viewport.height = specification.swapchainExtent.height;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vk::Rect2D scissor = {};
        scissor.offset.x = 0.0f;
        scissor.offset.y = 0.0f;
        scissor.extent = specification.swapchainExtent;
        vk::PipelineViewportStateCreateInfo viewportState = {};
        viewportState.flags = vk::PipelineViewportStateCreateFlags();
        viewportState.viewportCount = 1;
        viewportState.pViewports = &viewport;
        viewportState.scissorCount = 1;
        viewportState.pScissors = &scissor;
        pipelineInfo.pViewportState = &viewportState;

        // 5. Rasterizer
        vk::PipelineRasterizationStateCreateInfo rasterizer = {};
        rasterizer.flags = vk::PipelineRasterizationStateCreateFlags();
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = vk::PolygonMode::eFill;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = vk::CullModeFlagBits::eBack;
        rasterizer.frontFace = vk::FrontFace::eCounterClockwise;
        rasterizer.depthBiasEnable = VK_FALSE;
        pipelineInfo.pRasterizationState = &rasterizer;

        // 6. Fragment Shader
        if (debug) {
            std::cout << "Create fragment shader module." << std::endl;
        }
        vk::ShaderModule fragmentShader = vkUtil::createModule(
            specification.fragmentFilePath, specification.device, debug);
        vk::PipelineShaderStageCreateInfo fragmentShaderInfo = {};
        fragmentShaderInfo.flags = vk::PipelineShaderStageCreateFlags();
        fragmentShaderInfo.stage = vk::ShaderStageFlagBits::eFragment;
        fragmentShaderInfo.module = fragmentShader;
        fragmentShaderInfo.pName = "main";
        shadersStages.push_back(fragmentShaderInfo);

        // shader stages are complete (for now)
        pipelineInfo.stageCount = shadersStages.size();
        pipelineInfo.pStages = shadersStages.data();

        // Depth Stencil
        vk::PipelineDepthStencilStateCreateInfo depthInfo;
        depthInfo.flags = vk::PipelineDepthStencilStateCreateFlags();
        depthInfo.depthTestEnable = true;
        depthInfo.depthWriteEnable = true;
        depthInfo.depthCompareOp = vk::CompareOp::eLess;
        depthInfo.depthBoundsTestEnable = false;
        depthInfo.stencilTestEnable = false;
        pipelineInfo.pDepthStencilState = &depthInfo;

        // 7. Multisampling
        vk::PipelineMultisampleStateCreateInfo multisampling = {};
        multisampling.flags = vk::PipelineMultisampleStateCreateFlags();
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;
        pipelineInfo.pMultisampleState = &multisampling;

        // 8. Color blend
        vk::PipelineColorBlendAttachmentState colorBlendAttachment = {};
        colorBlendAttachment.colorWriteMask =
            vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
            vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
        colorBlendAttachment.blendEnable = VK_FALSE;
        vk::PipelineColorBlendStateCreateInfo colorBlending = {};
        colorBlending.flags = vk::PipelineColorBlendStateCreateFlags();
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.logicOp = vk::LogicOp::eCopy;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &colorBlendAttachment;
        colorBlending.blendConstants[0] = 0.0f;
        colorBlending.blendConstants[1] = 0.0f;
        colorBlending.blendConstants[2] = 0.0f;
        colorBlending.blendConstants[3] = 0.0f;
        pipelineInfo.pColorBlendState = &colorBlending;

        // Pipeline layout
        if (debug) {
            std::cout << "Create Pipeline Layout." << std::endl;
        }
        vk::PipelineLayout layout = make_pipeline_layout(
            specification.device, specification.descriptorSetLayouts, debug);
        pipelineInfo.layout = layout;

        // Render pass
        if (debug) {
            std::cout << "Create Render Pass." << std::endl;
        }
        vk::RenderPass renderPass = make_renderpass(
            specification.device, specification.swapchainImageFormat,
            specification.depthFormat, debug);
        pipelineInfo.renderPass = renderPass;

        // extra
        pipelineInfo.basePipelineHandle = nullptr;

        // make the pipeline
        if (debug) {
            std::cout << "Create Graphics Pipeline." << std::endl;
        }
        vk::Pipeline graphicsPipeline;
        try {
            graphicsPipeline = (specification.device.createGraphicsPipeline(
                                    nullptr, pipelineInfo))
                                   .value;
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Failed to create the Graphics Pipeline!"
                          << std::endl;
            }
        }

        GraphicsPipelineOutBundle output = {};
        output.layout = layout;
        output.renderPass = renderPass;
        output.pipeline = graphicsPipeline;

        specification.device.destroyShaderModule(vertexShader);
        specification.device.destroyShaderModule(fragmentShader);

        return output;
    }
}
