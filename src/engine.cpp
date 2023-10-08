#include "engine.h"
#include "commands.h"
#include "device.h"
#include "framebuffer.h"
#include "instance.h"
#include "logging.h"
#include "pipeline.h"
#include "swapchain.h"
#include "sync.h"

Engine::Engine(int width, int height, GLFWwindow *window, bool debugMode) {
    this->width = width;
    this->height = height;
    this->window = window;
    this->debugMode = debugMode;

    if (debugMode) {
        std::cout << "Making a graphics engine\n";
    }

    make_instance();
    make_device();
    make_pipeline();
    finalize_setup();
    make_assets();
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
    make_swapchain();
    frameNumber = 0;
}

void Engine::make_swapchain() {
    vkInit::SwapChainBundle bundle = vkInit::create_swapchain(
        device, physicalDevice, surface, width, height, debugMode);
    swapchain = bundle.swapchain;
    swapchainFrames = bundle.frames;
    swapchainFormat = bundle.format;
    swapchainExtent = bundle.extent;
    maxFramesInFlight = static_cast<int>(swapchainFrames.size());
}

void Engine::recreate_swapchain() {
    // stall the windowing library until we have valid width
    width = 0, height = 0;
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }

    device.waitIdle();

    cleanup_swapchain();
    make_swapchain();
    make_framebuffers();
    make_frame_sync_objects();

    // recreate command buffers for each frame
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    vkInit::make_frame_command_buffers(commandBufferInput, debugMode);
}

void Engine::make_pipeline() {
    // NOTE: this is ugly, but ok for now
    auto currentPath = std::filesystem::current_path(); // this should be root
    std::string shadersPathStr{currentPath.u8string() + "\\src\\shaders"};
    if (!std::filesystem::is_directory(
            std::filesystem::status(shadersPathStr))) {
        std::string msg = "Please run the application from the project root,";
        msg += " or modify access to the shaders directory manually.";
        msg += " See also Engine::make_pipeline().";
        throw std::runtime_error(msg);
    }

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
    pipelineLayout = output.layout;
    renderPass = output.renderPass;
    pipeline = output.pipeline;
}

void Engine::make_framebuffers() {
    vkInit::FrameBufferInput frameBufferInput;
    frameBufferInput.device = device;
    frameBufferInput.renderPass = renderPass;
    frameBufferInput.swapchainExtent = swapchainExtent;
    vkInit::make_framebuffers(frameBufferInput, swapchainFrames, debugMode);
}

void Engine::make_frame_sync_objects() {
    // 1 fench for the draw commands
    // 2 semiphores image availability and render finished
    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        frame.inFlight = vkInit::make_fence(device, debugMode);
        frame.imageAvailable = vkInit::make_semaphore(device, debugMode);
        frame.renderFinished = vkInit::make_semaphore(device, debugMode);
    }
}

void Engine::finalize_setup() {
    // 1. Framebuffers
    make_framebuffers();

    // 2. Command pool
    commandPool =
        vkInit::make_command_pool(device, physicalDevice, surface, debugMode);

    // 3. Command buffers
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    mainCommandBuffer =
        vkInit::make_command_buffer(commandBufferInput, debugMode);
    vkInit::make_frame_command_buffers(commandBufferInput, debugMode);

    // 4. synch structures
    make_frame_sync_objects();
}

void Engine::make_assets() {
    meshes = new VertexMenagerie();

    // x y r g b (i.e. position 2 floats, color 3 floats)
    std::vector<float> vertices = {{0.0f, -0.05f, 0.0f, 1.0f, 0.0f, 0.05f,
                                    0.05f, 0.0f, 1.0f, 0.0f, -0.05f, 0.05f,
                                    0.0f, 1.0f, 0.0f}};
    MeshTypes type = MeshTypes::TRIANGLE;
    meshes->consume(type, vertices);
    FinalizationData finalizationData;
    finalizationData.logicalDevice = device;
    finalizationData.physicalDevice = physicalDevice;
    finalizationData.queue = graphicsQueue;
    finalizationData.commandBuffer = mainCommandBuffer;
    meshes->finalize(finalizationData);
}

void Engine::prepare_scene(vk::CommandBuffer commandBuffer) {
    vk::Buffer vertexBuffers[] = {meshes->vertexBuffer.vkBuffer};
    vk::DeviceSize offsets[] = {0};
    commandBuffer.bindVertexBuffers(0, 1, vertexBuffers, offsets);
}

void Engine::record_draw_commands(vk::CommandBuffer commandBuffer,
                                  uint32_t imageIdx, Scene *scene) {
    vk::CommandBufferBeginInfo beginInfo = {};

    try {
        commandBuffer.begin(beginInfo);
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to begin recording command buffer"
                      << std::endl;
        }
    }

    vk::RenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.renderPass = renderPass;
    renderPassInfo.framebuffer = swapchainFrames[imageIdx].frameBuffer;
    renderPassInfo.renderArea.offset.x = 0;
    renderPassInfo.renderArea.offset.y = 0;
    renderPassInfo.renderArea.extent = swapchainExtent;
    vk::ClearValue clearColor = {std::array<float, 4>{1.0f, 0.5f, 0.25f, 1.0f}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    commandBuffer.beginRenderPass(&renderPassInfo,
                                  vk::SubpassContents::eInline);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);

    prepare_scene(commandBuffer);
    int firstVertex = meshes->offsets.find(MeshTypes::TRIANGLE)->second;
    int vertexCount = meshes->sizes.find(MeshTypes::TRIANGLE)->second;

    for (glm::vec3 position : scene->trianglePositions) {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
        vkUtil::ObjectData objectData;
        objectData.model = model;
        commandBuffer.pushConstants(pipelineLayout,
                                    vk::ShaderStageFlagBits::eVertex, 0,
                                    sizeof(objectData), &objectData);
        commandBuffer.draw(vertexCount, 1, firstVertex, 0);
    }
    commandBuffer.endRenderPass();

    try {
        commandBuffer.end();
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to finish recording command buffer"
                      << std::endl;
        }
    }
}

void Engine::render(Scene *scene) {
    // check if path clear (i.e. fence)
    device.waitForFences(1, &swapchainFrames[frameNumber].inFlight, VK_TRUE,
                         UINT64_MAX);
    device.resetFences(1, &swapchainFrames[frameNumber].inFlight);

    // grab image from swapchain
    uint32_t imageIdx;
    try {
        vk::ResultValue acquireImg = device.acquireNextImageKHR(
            swapchain, UINT64_MAX, swapchainFrames[frameNumber].imageAvailable,
            nullptr);
        imageIdx = acquireImg.value;
    } catch (vk::OutOfDateKHRError err) {
        recreate_swapchain();
        return;
    } catch (vk::IncompatibleDisplayKHRError error) {
        recreate_swapchain();
        return;
    } catch (vk::SystemError err) {
        std::cout << "Failed to acquire swapchain image!" << std::endl;
    }

    vk::CommandBuffer commandBuffer =
        swapchainFrames[frameNumber].commandBuffer;
    commandBuffer.reset();

    // render to the image
    record_draw_commands(commandBuffer, imageIdx, scene);

    vk::SubmitInfo submitInfo = {};
    vk::Semaphore waitSemaphores[] = {
        swapchainFrames[frameNumber].imageAvailable};
    vk::PipelineStageFlags waitStages[] = {
        vk::PipelineStageFlagBits::eColorAttachmentOutput};
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    vk::Semaphore signalSemaphores[] = {
        swapchainFrames[frameNumber].renderFinished};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    try {
        graphicsQueue.submit(submitInfo, swapchainFrames[frameNumber].inFlight);
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to submit draw command buffer" << std::endl;
        }
    }

    // present to the screen (only after renderFinished)
    vk::PresentInfoKHR presentInfo = {};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    vk::SwapchainKHR swapchains[] = {swapchain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapchains;
    presentInfo.pImageIndices = &imageIdx;

    vk::Result presentResult;
    try {
        presentResult = presentQueue.presentKHR(presentInfo);
    } catch (vk::OutOfDateKHRError err) {
        presentResult = vk::Result::eErrorOutOfDateKHR;
    }

    if (presentResult == vk::Result::eErrorOutOfDateKHR ||
        presentResult == vk::Result::eSuboptimalKHR) {
        recreate_swapchain();
        return;
    }

    // limiting to maxFramesInFlight
    frameNumber = (frameNumber + 1) % maxFramesInFlight;
}

void Engine::cleanup_swapchain() {
    for (vkUtil::SwapChainFrame frame : swapchainFrames) {
        device.destroyImageView(frame.imageView);
        device.destroyFramebuffer(frame.frameBuffer);
        device.destroyFence(frame.inFlight);
        device.destroySemaphore(frame.imageAvailable);
        device.destroySemaphore(frame.renderFinished);
    }
    device.destroySwapchainKHR(swapchain);
}

Engine::~Engine() {
    device.waitIdle();

    if (debugMode) {
        std::cout << "Goodbye see you!\n";
    }

    device.destroyCommandPool(commandPool);
    device.destroyPipeline(pipeline);
    device.destroyPipelineLayout(pipelineLayout);
    device.destroyRenderPass(renderPass);
    cleanup_swapchain();
    delete meshes;
    device.destroy();
    instance.destroySurfaceKHR(surface);
    instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
    glfwTerminate();
}
