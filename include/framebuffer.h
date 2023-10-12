#pragma once
#include "config.h"
#include "frame.h"

namespace vkInit {

    struct FrameBufferInput {
        vk::Device device;
        std::unordered_map<PipelineTypes, vk::RenderPass> typeToRenderPass;
        vk::Extent2D swapchainExtent;
    };

    void make_framebuffers(FrameBufferInput inputBundle,
                           std::vector<vkUtil::SwapChainFrame> &frames,
                           bool debug) {

        for (int i = 0; i < frames.size(); i++) {
            // sky frame buffer
            std::vector<vk::ImageView> attachments = {frames[i].imageView};

            vk::FramebufferCreateInfo frameBufferInfo = {};
            frameBufferInfo.flags = vk::FramebufferCreateFlags();
            frameBufferInfo.renderPass =
                inputBundle.typeToRenderPass[PipelineTypes::SKY];
            frameBufferInfo.attachmentCount = attachments.size();
            frameBufferInfo.pAttachments = attachments.data();
            frameBufferInfo.width = inputBundle.swapchainExtent.width;
            frameBufferInfo.height = inputBundle.swapchainExtent.height;
            frameBufferInfo.layers = 1;

            try {
                frames[i].typeToFrameBuffer[PipelineTypes::SKY] =
                    inputBundle.device.createFramebuffer(frameBufferInfo);

                if (debug) {
                    std::cout << "Created  sky framebuffer for frame " << i
                              << std::endl;
                }
            } catch (vk::SystemError err) {
                if (debug) {
                    std::cout << "Failed to create sky framebuffer for frame "
                              << i << std::endl;
                }
            }

            // Standard frame buffer
            attachments.push_back(frames[i].depthBufferView);

            frameBufferInfo.renderPass =
                inputBundle.typeToRenderPass[PipelineTypes::STANDARD];
            frameBufferInfo.attachmentCount = attachments.size();
            frameBufferInfo.pAttachments = attachments.data();

            try {
                frames[i].typeToFrameBuffer[PipelineTypes::STANDARD] =
                    inputBundle.device.createFramebuffer(frameBufferInfo);

                if (debug) {
                    std::cout << "Created standard framebuffer for frame " << i
                              << std::endl;
                }
            } catch (vk::SystemError err) {
                if (debug) {
                    std::cout
                        << "Failed to create standard framebuffer for frame "
                        << i << std::endl;
                }
            }
        }
    }

}
