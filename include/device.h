#pragma once
#include "config.h"
#include "logging.h"
#include "queue_families.h"

namespace vkInit {

    /**
     * @brief check if a given physical device can satisfy a list of requested
     * device extensions.
     */
    bool checkDeviceExtensionSupport(
        const vk::PhysicalDevice &device,
        const std::vector<const char *> &requestedExtensions) {

        std::set<std::string> requiredExtensions(requestedExtensions.begin(),
                                                 requestedExtensions.end());

        // std::cout << "Device can support extensions:\n";
        for (vk::ExtensionProperties &extensionProps :
             device.enumerateDeviceExtensionProperties()) {
            // std::cout << "\t\"" << extensionProps.extensionName << "\"\n";

            // remove this from the list of required extension
            // (set checks for equality automatically)
            requiredExtensions.erase(extensionProps.extensionName);
        }

        // if the set is empty, then all requirements are met
        return requiredExtensions.empty();
    }

    bool isSuitable(const vk::PhysicalDevice &device) {
        // Get device properties
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(device, &deviceProperties);

        std::cout << "Checking if device '" << deviceProperties.deviceName
                  << "' is suitable.\n";

        // Check if the device is a dedicated GPU
        if (deviceProperties.deviceType !=
            VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            std::cout << "Device '" << deviceProperties.deviceName
                      << "' is not a dedicated GPU!\n";
            return false;
        }

        /**
         * A device is suitable if it can present to the screen, i.e. support
         * the swapchain extension
         */
        const std::vector<const char *> requestedExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        std::cout << "Requesting device extensions:\n";
        for (const char *extension : requestedExtensions) {
            std::cout << "\t\"" << extension << "\"\n";
        }

        if (bool extensionSupported =
                checkDeviceExtensionSupport(device, requestedExtensions)) {
            std::cout << "Device can support the requested extensions!\n";
        } else {
            std::cout << "Device can't support the requested extensions!\n";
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
    vk::PhysicalDevice choosePhysicalDevice(vk::Instance &instance) {
        // choose a physical device
        std::vector<vk::PhysicalDevice> availableDevices =
            instance.enumeratePhysicalDevices();

        std::cout << "There are " << availableDevices.size()
                  << " physical devices available on this system.\n";

        for (vk::PhysicalDevice device : availableDevices) {
            logDeviceProperties(device);

            if (isSuitable(device)) {
                // NOTE: beware that we return the first suitable one
                return device;
            }
        }

        return nullptr;
    }

    vk::Device createLogicalDevice(const vk::PhysicalDevice &physicalDevice,
                                   vk::SurfaceKHR &surface) {
        vkUtil::QueueFamilyIndices indices =
            vkUtil::findQueueFamilies(physicalDevice, surface);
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

        std::vector<const char *> deviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        vk::PhysicalDeviceFeatures deviceFeatures =
            vk::PhysicalDeviceFeatures();

        std::vector<const char *> enabledLayers;
        // enabledLayers.push_back("VK_LAYER_KHRONOS_validation");

        vk::DeviceCreateInfo deviceInfo = vk::DeviceCreateInfo(
            vk::DeviceCreateFlags(), queueCreateInfo.size(),
            queueCreateInfo.data(), enabledLayers.size(), enabledLayers.data(),
            deviceExtensions.size(), deviceExtensions.data(), &deviceFeatures);

        try {
            vk::Device device = physicalDevice.createDevice(deviceInfo);
            return device;
        } catch (vk::SystemError err) {
            throw std::runtime_error("Device creation failed!\n");
        }

        return nullptr;
    }

    std::array<vk::Queue, 2> getQueues(vk::PhysicalDevice physicalDevice,
                                       vk::Device device,
                                       vk::SurfaceKHR &surface) {
        vkUtil::QueueFamilyIndices indices =
            vkUtil::findQueueFamilies(physicalDevice, surface);
        return {{
            device.getQueue(indices.graphicsFamily.value(), 0),
            device.getQueue(indices.presentFamily.value(), 0),
        }};
    }

}