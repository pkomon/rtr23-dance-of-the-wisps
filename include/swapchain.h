#pragma once
#include "config.h"
#include "frame.h"
#include "image.h"
#include "logging.h"
#include "queue_families.h"

namespace vkInit {

    struct SwapChainSupportDetails {
        vk::SurfaceCapabilitiesKHR capabilities;
        std::vector<vk::SurfaceFormatKHR> formats;
        std::vector<vk::PresentModeKHR> presentModes;
    };

    struct SwapChainBundle {
        vk::SwapchainKHR swapchain;
        std::vector<vkUtil::SwapChainFrame> frames;
        vk::Format format;
        vk::Extent2D extent;
    };

    SwapChainSupportDetails querySwapchainSupport(vk::PhysicalDevice device,
                                                  vk::SurfaceKHR surface) {
        SwapChainSupportDetails support;
        support.capabilities = device.getSurfaceCapabilitiesKHR(surface);

        // std::cout << "\tminimum image count: "
        //           << support.capabilities.minImageCount << "\n";
        // std::cout << "\tmaximum image count: "
        //           << support.capabilities.maxImageCount << "\n";

        // std::cout << "\tcurrent extent: \n";
        // std::cout << "\t\twidth: " << support.capabilities.currentExtent.width
        //           << "\n";
        // std::cout << "\t\theight: " << support.capabilities.currentExtent.height
        //           << "\n";

        // std::cout << "\tminimum supported extent: \n";
        // std::cout << "\t\twidth: " << support.capabilities.minImageExtent.width
        //           << "\n";
        // std::cout << "\t\theight: "
        //           << support.capabilities.minImageExtent.height << "\n";

        // std::cout << "\tmaximum supported extent: \n";
        // std::cout << "\t\twidth: " << support.capabilities.maxImageExtent.width
        //           << "\n";
        // std::cout << "\t\theight: "
        //           << support.capabilities.maxImageExtent.height << "\n";

        // std::cout << "\tmaximum image array layers: "
        //           << support.capabilities.maxImageArrayLayers << "\n";

        // std::cout << "\tsupported transforms:\n";
        // std::vector<std::string> stringList =
        //     logTransformBits(support.capabilities.supportedTransforms);
        // for (std::string line : stringList) {
        //     std::cout << "\t\t" << line << "\n";
        // }

        // std::cout << "\tcurrent transform:\n";
        // stringList = logTransformBits(support.capabilities.currentTransform);
        // for (std::string line : stringList) {
        //     std::cout << "\t\t" << line << "\n";
        // }

        // std::cout << "\tsupported alpha operations:\n";
        // stringList =
        //     logAlphaCompositeBits(support.capabilities.supportedCompositeAlpha);
        // for (std::string line : stringList) {
        //     std::cout << "\t\t" << line << "\n";
        // }

        // std::cout << "\tsupported image usage:\n";
        // stringList =
        //     logImageUsageBits(support.capabilities.supportedUsageFlags);
        // for (std::string line : stringList) {
        //     std::cout << "\t\t" << line << "\n";
        // }

        support.formats = device.getSurfaceFormatsKHR(surface);

        // for (vk::SurfaceFormatKHR supportedFormat : support.formats) {
        //     std::cout << "supported pixel format: "
        //               << vk::to_string(supportedFormat.format) << "\n";
        //     std::cout << "supported color space: "
        //               << vk::to_string(supportedFormat.colorSpace) << "\n";
        // }

        support.presentModes = device.getSurfacePresentModesKHR(surface);
        // for (vk::PresentModeKHR presentMode : support.presentModes) {
        //     std::cout << "\t" << logPresentMode(presentMode) << "\n";
        // }

        return support;
    }

    vk::SurfaceFormatKHR
    chooseSwapchainSurfaceFormat(std::vector<vk::SurfaceFormatKHR> formats) {
        for (vk::SurfaceFormatKHR format : formats) {
            if (format.format == vk::Format::eB8G8R8A8Unorm &&
                format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
                return format;
            }
        }

        return formats[0];
    }

    vk::PresentModeKHR
    chooseSwapchainPresentMode(std::vector<vk::PresentModeKHR> presentModes) {
        for (vk::PresentModeKHR presentMode : presentModes) {
            if (presentMode == vk::PresentModeKHR::eMailbox) {
                return presentMode;
            }
        }

        return vk::PresentModeKHR::eFifo;
    }

    vk::Extent2D
    chooseSwapchainExtent(uint32_t width, uint32_t height,
                          vk::SurfaceCapabilitiesKHR capabilities) {
        if (capabilities.currentExtent.width != UINT32_MAX) {
            return capabilities.currentExtent;
        } else {
            vk::Extent2D extent = {width, height};
            extent.width = std::min(
                capabilities.maxImageExtent.width,
                std::max(capabilities.minImageExtent.width, extent.width));
            extent.height = std::min(
                capabilities.maxImageExtent.height,
                std::max(capabilities.minImageExtent.height, extent.height));

            return extent;
        }
    }

    SwapChainBundle createSwapchain(vk::Device logicalDevice,
                                    vk::PhysicalDevice physicalDevice,
                                    vk::SurfaceKHR surface, int width,
                                    int height) {
        SwapChainSupportDetails support =
            querySwapchainSupport(physicalDevice, surface);
        vk::SurfaceFormatKHR format =
            chooseSwapchainSurfaceFormat(support.formats);
        vk::PresentModeKHR presentMode =
            chooseSwapchainPresentMode(support.presentModes);
        vk::Extent2D extent =
            chooseSwapchainExtent(width, height, support.capabilities);
        uint32_t imageCount = std::min(support.capabilities.maxImageCount,
                                       support.capabilities.minImageCount + 1);

        vk::SwapchainCreateInfoKHR createInfo = vk::SwapchainCreateInfoKHR(
            vk::SwapchainCreateFlagsKHR(), surface, imageCount, format.format,
            format.colorSpace, extent, 1, vk::ImageUsageFlagBits::eStorage);

        vkUtil::QueueFamilyIndices indices =
            vkUtil::findQueueFamilies(physicalDevice, surface);
        uint32_t queueFamilyIndices[] = {indices.graphicsFamily.value(),
                                         indices.presentFamily.value()};

        if (indices.graphicsFamily.value() != indices.presentFamily.value()) {
            createInfo.imageSharingMode = vk::SharingMode::eConcurrent;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        } else {
            createInfo.imageSharingMode = vk::SharingMode::eExclusive;
        }

        createInfo.preTransform = support.capabilities.currentTransform;
        createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
        createInfo.presentMode = presentMode;
        createInfo.clipped = VK_TRUE;
        createInfo.oldSwapchain = vk::SwapchainKHR(nullptr);

        SwapChainBundle bundle{};
        try {
            bundle.swapchain = logicalDevice.createSwapchainKHR(createInfo);
        } catch (vk::SystemError err) {
            throw std::runtime_error("Failed to create swapchain!");
        }

        std::vector<vk::Image> images =
            logicalDevice.getSwapchainImagesKHR(bundle.swapchain);
        bundle.frames.resize(images.size());

        for (size_t i = 0; i < images.size(); ++i) {
            bundle.frames[i].image = images[i];
            bundle.frames[i].imageView = vkImage::makeImageView(
                logicalDevice, images[i], format.format,
                vk::ImageAspectFlagBits::eColor, vk::ImageViewType::e2D, 1);
        }

        bundle.format = format.format;
        bundle.extent = extent;

        return bundle;
    }

}