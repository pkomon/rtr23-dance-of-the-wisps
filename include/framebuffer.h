#pragma once
#include "config.h"
#include "frame.h"

namespace vkInit {

    struct FrameBufferInput {
        vk::Device device;
        vk::RenderPass renderPass;
        vk::Extent2D swapchainExtent;
    };

    void make_framebuffers(FrameBufferInput inputBundle,
                           std::vector<vkUtil::SwapChainFrame> &frames,
                           bool debug) {

        for (int i = 0; i < frames.size(); i++) {
            std::vector<vk::ImageView> attachments = {
                frames[i].imageView, frames[i].depthBufferView};

            vk::FramebufferCreateInfo frameBufferInfo = {};
            frameBufferInfo.flags = vk::FramebufferCreateFlags();
            frameBufferInfo.renderPass = inputBundle.renderPass;
            frameBufferInfo.attachmentCount = attachments.size();
            frameBufferInfo.pAttachments = attachments.data();
            frameBufferInfo.width = inputBundle.swapchainExtent.width;
            frameBufferInfo.height = inputBundle.swapchainExtent.height;
            frameBufferInfo.layers = 1;

            try {
                frames[i].frameBuffer =
                    inputBundle.device.createFramebuffer(frameBufferInfo);

                if (debug) {
                    std::cout << "Created framebuffer for frame " << i
                              << std::endl;
                }
            } catch (vk::SystemError err) {
                if (debug) {
                    std::cout << "Failed to create framebuffer for frame " << i
                              << std::endl;
                }
            }
        }
    }

}
