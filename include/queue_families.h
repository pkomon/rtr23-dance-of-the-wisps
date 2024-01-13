#pragma once
#include "config.h"

namespace vkUtil {

    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;

        bool isComplete() {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    /**
     * @brief suitable queue family indices on the given physical device.
     * @returns a struct holding the queue family indices
     */
    QueueFamilyIndices findQueueFamilies(const vk::PhysicalDevice &device,
                                         vk::SurfaceKHR &surface) {
        QueueFamilyIndices indices;

        std::vector<vk::QueueFamilyProperties> queueFamProps =
            device.getQueueFamilyProperties();

        // std::cout << "System can support " << queueFamProps.size()
        //           << " queue families.\n";

        int i = 0;
        for (vk::QueueFamilyProperties queueFamProp : queueFamProps) {
            if (queueFamProp.queueFlags & vk::QueueFlagBits::eGraphics) {
                indices.graphicsFamily = i;
                // std::cout << "Queue Family " << i << " is suitable for"
                //           << " graphics.\n";
            }

            if (device.getSurfaceSupportKHR(i, surface)) {
                indices.presentFamily = i;
                // std::cout << "Queue Family " << i << " is suitable for"
                //           << " presenting.\n";
            }

            if (indices.isComplete()) {
                break;
            }

            i++;
        }

        return indices;
    }
}