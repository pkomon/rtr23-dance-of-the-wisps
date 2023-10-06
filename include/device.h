#pragma once
#include "config.h"

namespace vkInit {

    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;

        bool isComplete() {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    void log_device_properties(const vk::PhysicalDevice &device) {
        vk::PhysicalDeviceProperties properties = device.getProperties();

        std::cout << "Device name: " << properties.deviceName << "\n";
        std::cout << "Device type: ";
        switch (properties.deviceType) {
        case (vk::PhysicalDeviceType::eCpu):
            std::cout << "CPU\n";
            break;
        case (vk::PhysicalDeviceType::eDiscreteGpu):
            std::cout << "Discrete GPU\n";
            break;
        case (vk::PhysicalDeviceType::eIntegratedGpu):
            std::cout << "Integrated GPU\n";
            break;
        case (vk::PhysicalDeviceType::eVirtualGpu):
            std::cout << "Virtual GPU\n";
            break;
        default:
            std::cout << "Other\n";
            break;
        }
    }

    /**
     * @brief check if a given physical device can satisfy a list of requested
     * device extensions.
     */
    bool checkDeviceExtensionSupport(
        const vk::PhysicalDevice &device,
        const std::vector<const char *> &requestedExtensions,
        const bool &debug) {

        std::set<std::string> requiredExtensions(requestedExtensions.begin(),
                                                 requestedExtensions.end());

        if (debug) {
            std::cout << "Device can support extensions:\n";
        }

        for (vk::ExtensionProperties &extensionProps :
             device.enumerateDeviceExtensionProperties()) {
            if (debug) {
                std::cout << "\t\"" << extensionProps.extensionName << "\"\n";
            }

            // remove this from the list of required extension
            // (set checks for equality automatically)
            requiredExtensions.erase(extensionProps.extensionName);
        }

        // if the set is empty, then all requirements are met
        return requiredExtensions.empty();
    }

    bool isSuitable(const vk::PhysicalDevice &device, bool debug) {

        if (debug) {
            std::cout << "Checking if device is suitable\n";
        }

        /**
         * A device is suitable if it can present to the screen, i.e. support
         * the swapchain extension
         */
        const std::vector<const char *> requestedExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        if (debug) {
            std::cout << "Requesting device extensions:\n";

            for (const char *extension : requestedExtensions) {
                std::cout << "\t\"" << extension << "\"\n";
            }
        }

        if (bool extensionSupported = checkDeviceExtensionSupport(
                device, requestedExtensions, debug)) {
            if (debug) {
                std::cout << "Device can support the requested extensions!\n";
            }
        } else {
            if (debug) {
                std::cout << "Device can't support the requested extensions!\n";
            }

            return false;
        }

        return true;
    }

    /**
     * @brief we return the first PhysicalDevice out of available and suitable
     * devices. If not found, nullptr.
     *
     * @see also #isSuitable().
     */
    vk::PhysicalDevice choose_physical_device(vk::Instance &instance,
                                              bool debug) {
        if (debug) {
            std::cout << "Choosing physical device...\n";
        }

        // choose a physical device
        std::vector<vk::PhysicalDevice> availableDevices =
            instance.enumeratePhysicalDevices();

        if (debug) {
            std::cout << "There are " << availableDevices.size()
                      << " physical devices available on this system.\n";
        }

        for (vk::PhysicalDevice device : availableDevices) {
            if (debug) {
                log_device_properties(device);
            }

            if (isSuitable(device, debug)) {
                // NOTE: beware that we return the first suitable one
                return device;
            }
        }

        return nullptr;
    }

    /**
     * @brief suitable queue family indices on the given physical device.
     * @returns a struct holding the queue family indices
     */
    QueueFamilyIndices findQueueFamilies(const vk::PhysicalDevice &device,
                                         vk::SurfaceKHR &surface, bool debug) {
        QueueFamilyIndices indices;

        std::vector<vk::QueueFamilyProperties> queueFamProps =
            device.getQueueFamilyProperties();

        if (debug) {
            std::cout << "System can support " << queueFamProps.size()
                      << " queue families.\n";
        }

        int i = 0;
        for (vk::QueueFamilyProperties queueFamProp : queueFamProps) {
            if (queueFamProp.queueFlags & vk::QueueFlagBits::eGraphics) {
                indices.graphicsFamily = i;

                if (debug) {
                    std::cout << "Queue Family " << i << " is suitable for"
                              << " graphics.\n";
                }
            }

            if (device.getSurfaceSupportKHR(i, surface)) {
                indices.presentFamily = i;
                if (debug) {
                    std::cout << "Queue Family " << i << " is suitable for"
                              << " presenting.\n";
                }
            }

            if (indices.isComplete()) {
                break;
            }

            i++;
        }

        return indices;
    }

    vk::Device create_logical_device(const vk::PhysicalDevice &physicalDevice,
                                     vk::SurfaceKHR &surface, bool debug) {
        QueueFamilyIndices indices =
            findQueueFamilies(physicalDevice, surface, debug);
        std::vector<uint32_t> uniqueIndices;
        uniqueIndices.push_back(indices.graphicsFamily.value());
        if (indices.graphicsFamily.value() != indices.presentFamily.value()) {
            uniqueIndices.push_back(indices.presentFamily.value());
        }

        float queuePriority = 1.0f;

        std::vector<vk::DeviceQueueCreateInfo> queueCreateInfo;
        for (uint32_t queueFamIdx : uniqueIndices) {
            queueCreateInfo.push_back(vk::DeviceQueueCreateInfo(
                vk::DeviceQueueCreateFlags(), queueFamIdx, 1, &queuePriority));
        }

        vk::PhysicalDeviceFeatures deviceFeatures =
            vk::PhysicalDeviceFeatures();

        std::vector<const char *> enabledLayers;
        if (debug) {
            enabledLayers.push_back("VK_LAYER_KHRONOS_validation");
        }

        vk::DeviceCreateInfo deviceInfo = vk::DeviceCreateInfo(
            vk::DeviceCreateFlags(), queueCreateInfo.size(),
            queueCreateInfo.data(), enabledLayers.size(), enabledLayers.data(),
            0, nullptr, &deviceFeatures);

        try {
            vk::Device device = physicalDevice.createDevice(deviceInfo);
            if (debug) {
                std::cout << "GPU has been successfully abstracted!\n";
            }
            return device;
        } catch (vk::SystemError err) {
            if (debug) {
                std::cout << "Device creation failed!\n";
            }
        }

        return nullptr;
    }

    std::array<vk::Queue, 2> get_queues(vk::PhysicalDevice physicalDevice,
                                       vk::Device device,
                                       vk::SurfaceKHR &surface, bool debug) {
        QueueFamilyIndices indices =
            findQueueFamilies(physicalDevice, surface, debug);
        return {{
            device.getQueue(indices.graphicsFamily.value(), 0),
            device.getQueue(indices.presentFamily.value(), 0),
        }};
    }

}