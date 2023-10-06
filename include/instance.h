#pragma once
#include "config.h"

// namespace for creation functions/definitions etc.
namespace vkInit {
    bool supported(std::vector<const char *> &extensions,
                   std::vector<const char *> &layers, bool debug) {
        // check extension support
        std::vector<vk::ExtensionProperties> supportedExtensions =
            vk::enumerateInstanceExtensionProperties();

        if (debug) {
            std::cout << "Device can support the following extensions:\n";
            for (vk::ExtensionProperties supportedExtension :
                 supportedExtensions) {
                std::cout << "\t" << supportedExtension.extensionName << "\n";
            }
        }

        bool isFound;
        for (const char *extension : extensions) {
            isFound = false;
            for (vk::ExtensionProperties supportedExtension :
                 supportedExtensions) {
                if (strcmp(extension, supportedExtension.extensionName) == 0) {
                    isFound = true;
                    if (debug) {
                        std::cout << "Extension \"" << extension
                                  << "\" is supported!\n";
                    }
                }
            }

            if (!isFound) {
                if (debug) {
                    std::cout << "Extension \"" << extension
                              << "\" isn't supported!\n";
                }
                return false;
            }
        }

        // check layers
        std::vector<vk::LayerProperties> supportedLayers =
            vk::enumerateInstanceLayerProperties();
        if (debug) {
            std::cout << "Device can support the following layers:\n";
            for (vk::LayerProperties supportedLayer : supportedLayers) {
                std::cout << "\t" << supportedLayer.layerName << "\n";
            }
        }

        for (const char *layer : layers) {
            isFound = false;
            for (vk::LayerProperties supportedLayer : supportedLayers) {
                if (strcmp(layer, supportedLayer.layerName) == 0) {
                    isFound = true;
                    if (debug) {
                        std::cout << "Layer \"" << layer
                                  << "\" is supported!\n";
                    }
                }
            }

            if (!isFound) {
                if (debug) {
                    std::cout << "Layer \"" << layer << "\" isn't supported!\n";
                }
                return false;
            }
        }

        return true;
    }

    vk::Instance make_instance(bool debug, const char *applicationName) {
        if (debug) {
            std::cout << "Making an instance...\n";
        }

        // scan the system to figure out which vulkan version is in support
        uint32_t version{0};
        vkEnumerateInstanceVersion(&version);

        if (debug) {
            std::cout << "System can support vulkan variant: "
                      << VK_API_VERSION_VARIANT(version)
                      << ", Major: " << VK_API_VERSION_MAJOR(version)
                      << ", Minor: " << VK_API_VERSION_MINOR(version)
                      << ", Patch: " << VK_API_VERSION_PATCH(version) << "\n";
        }

        // we can then either use this version
        // we should set the patch to 0 for best compatability/stability
        version &= ~(0xFFFU); // bitwise remove lower patch

        // or drop down to an earlier version to ensure compatability with more
        // devices
        version = VK_MAKE_API_VERSION(0, 1, 0, 0);

        // declare application information
        vk::ApplicationInfo appInfo = vk::ApplicationInfo(
            applicationName, version, "Doing it hard", version, version);

        // everything in vulkan is opt-in, so we need to query which extension
        // glfw needs in order to interface with vulkan
        uint32_t glfwExtensionCount = 0;
        const char **glfwExtensions;
        glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        std::vector<const char *> extensions(
            glfwExtensions, glfwExtensions + glfwExtensionCount);

        if (debug) {
            extensions.push_back("VK_EXT_debug_utils");
        }

        if (debug) {
            std::cout << "Extensions to be requested:\n";

            for (const char *extensionName : extensions) {
                std::cout << "\t\"" << extensionName << "\"\n";
            }
        }

        std::vector<const char *> layers;
        if (debug) {
            layers.push_back("VK_LAYER_KHRONOS_validation");
        }

        if (!supported(extensions, layers, debug)) {
            return nullptr;
        }

        vk::InstanceCreateInfo createInfo =
            vk::InstanceCreateInfo(vk::InstanceCreateFlags(), // structure type
                                   &appInfo, // pointer to the next instance
                                   static_cast<uint32_t>(layers.size()),
                                   layers.data(), // enabled layers
                                   static_cast<uint32_t>(extensions.size()),
                                   extensions.data() // enabled extensions
            );

        try {
            return vk::createInstance(createInfo, nullptr);
        } catch (vk::SystemError err) {
            std::cerr << "Failed to create instance." << '\n';
        }

        return nullptr;
    }
}
