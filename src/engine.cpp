#include "engine.h"
#include "device.h"
#include "instance.h"
#include "logging.h"
#include "pipeline.h"
#include "swapchain.h"

Engine::Engine() {
    if (debugMode) {
        std::cout << "Making a graphics engine\n";
    }

    build_glfw_window();
    make_instance();
    make_device();
    make_pipeline();
}

void Engine::build_glfw_window() {
    // initialize glfw
    glfwInit();

    // no default rendering client, we'll hook vulkan up
    // to the window later
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    // resizing breaks the swapchain, we'll disable it for now
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    // GLFWwindow* glfwCreateWindow (int width, int height, const char *title,
    // GLFWmonitor *monitor, GLFWwindow *share)
    if (window =
            glfwCreateWindow(width, height, "ID Tech 12", nullptr, nullptr)) {
        if (debugMode) {
            std::cout << "Successfully made a glfw window called \"ID Tech "
                         "12\", width: "
                      << width << ", height: " << height << '\n';
        }
    } else {
        if (debugMode) {
            std::cout << "GLFW window creation failed\n";
        }
    }
}

void Engine::make_instance() {
    instance = vkInit::make_instance(debugMode, "ID Tech 12");
    dldi = vk::DispatchLoaderDynamic(instance, vkGetInstanceProcAddr);

    if (debugMode) {
        debugMessenger = vkInit::make_debug_messenger(instance, dldi);
    }

    VkSurfaceKHR c_style_surface;
    if (glfwCreateWindowSurface(instance, window, nullptr, &c_style_surface) !=
        VK_SUCCESS) {
        if (debugMode) {
            std::cout << "Failed to abstract the glfw surface for Vulkan.\n";
        }
    } else if (debugMode) {
        std::cout << "Successfully abstracted the glfw surface for Vulkan.\n";
    }
    surface = c_style_surface;
}

void Engine::make_device() {
    physicalDevice = vkInit::choose_physical_device(instance, debugMode);
    device = vkInit::create_logical_device(physicalDevice, surface, debugMode);
    std::array<vk::Queue, 2> queues =
        vkInit::get_queues(physicalDevice, device, surface, debugMode);
    graphicsQueue = queues[0];
    presentQueue = queues[1];
    vkInit::SwapChainBundle bundle = vkInit::create_swapchain(
        device, physicalDevice, surface, width, height, debugMode);
    swapchain = bundle.swapchain;
    swapchainFrames = bundle.frames;
    swapchainFormat = bundle.format;
    swapchainExtent = bundle.extent;
}

void Engine::make_pipeline() {
    // NOTE: this is ugly, but ok for now
    auto currentPath =
        std::filesystem::current_path();       // this should return src
    auto rootPath = currentPath.parent_path(); // this should be root
    std::string shadersPathStr{rootPath.u8string() + "\\shaders"};
    std::string vertexFilePath = shadersPathStr + "\\vertex.spv";
    std::string fragmentFilePath = shadersPathStr + "\\fragment.spv";

    vkInit::GraphicsPipelineInBundle specification = {};
    specification.device = device;
    specification.vertexFilePath = vertexFilePath;
    specification.fragmentFilePath = fragmentFilePath;
    specification.swapchainExtent = swapchainExtent;
    specification.swapchainImageFormat = swapchainFormat;

    vkInit::GraphicsPipelineOutBundle output =
        vkInit::make_graphics_pipeline(specification, debugMode);
    layout = output.layout;
    renderPass = output.renderPass;
    pipeline = output.pipeline;
}

Engine::~Engine() {
    if (debugMode) {
        std::cout << "Goodbye see you!\n";
    }

    device.destroyPipeline(pipeline);
    device.destroyPipelineLayout(layout);
    device.destroyRenderPass(renderPass);

    for (vkUtil::SwapChainFrame frame : swapchainFrames) {
        device.destroyImageView(frame.imageView);
    }

    device.destroySwapchainKHR(swapchain);
    device.destroy();
    instance.destroySurfaceKHR(surface);
    instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
    glfwTerminate();
}