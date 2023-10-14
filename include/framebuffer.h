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
        std::stringstream msg;

        for (int i = 0; i < frames.size(); ++i) {
            std::vector<vk::ImageView> attachments = {frames[i].imageView};

            vk::FramebufferCreateInfo framebufferInfo;
            framebufferInfo.flags = vk::FramebufferCreateFlags();
            framebufferInfo.renderPass =
                inputBundle.typeToRenderPass[PipelineTypes::SCREEN];
            framebufferInfo.attachmentCount = attachments.size();
            framebufferInfo.pAttachments = attachments.data();
            framebufferInfo.width = inputBundle.swapchainExtent.width;
            framebufferInfo.height = inputBundle.swapchainExtent.height;
            framebufferInfo.layers = 1;

            try {
                frames[i].typeToFrameBuffer[PipelineTypes::SCREEN] =
                    inputBundle.device.createFramebuffer(framebufferInfo);
                msg << "Created screen framebuffer for frame " << i;
                std::cout << msg.str() << "\n";
            } catch (vk::SystemError err) {
                msg << "Failed to create screen framebuffer for " + i;
                throw std::runtime_error(msg.str());
            }
        }
    }

}
