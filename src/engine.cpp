#include "engine.h"
#include "commands.h"
#include "compute_pipeline.h"
#include "descriptor.h"
#include "device.h"
#include "framebuffer.h"
#include "instance.h"
#include "mesh.h"
#include "obj_mesh.h"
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
    make_descriptor_set_layouts();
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

    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        frame.logicalDevice = device;
        frame.physicalDevice = physicalDevice;
        frame.width = swapchainExtent.width;
        frame.height = swapchainExtent.height;
    }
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
    make_frame_resources();

    // recreate command buffers for each frame
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    vkInit::make_frame_command_buffers(commandBufferInput, debugMode);
}

void Engine::make_descriptor_set_layouts() {
    vkInit::DescriptorSetLayoutData bindings;

    // Screen
    bindings.count = 1;
    bindings.indices.push_back(0);
    bindings.types.push_back(vk::DescriptorType::eCombinedImageSampler);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eFragment);

    typeToFrameSetLayout[PipelineTypes::SCREEN] =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);

    // raytrace
    bindings.types[0] = vk::DescriptorType::eStorageImage;
    bindings.stages[0] = vk::ShaderStageFlagBits::eCompute;

    typeToFrameSetLayout[PipelineTypes::RAYTRACE] =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);
}

void Engine::make_pipeline() {
    // NOTE: this is ugly, but ok for now
    auto currentPath = std::filesystem::current_path(); // this should be root
    std::string shadersPathStr{currentPath.string() +
                               std::string("\\src\\shaders")};
    if (!std::filesystem::is_directory(
            std::filesystem::status(shadersPathStr))) {
        std::string msg = "Please run the application from the project root,";
        msg += " or modify access to the shaders directory manually.";
        msg += " See also Engine::make_pipeline().";
        throw std::runtime_error(msg);
    }

    // Compute: Raytrace
    std::string computeShaderPath = shadersPathStr + "\\raytracer.spv";
    vkInit::ComputePipelineBuilder computePipelineBuilder(device);
    computePipelineBuilder.specifyComputeShader(computeShaderPath);
    computePipelineBuilder.addDescriptorSetLayout(
        typeToFrameSetLayout[PipelineTypes::RAYTRACE]);
    vkInit::ComputePipelineOutBundle computeOutput =
        computePipelineBuilder.build();
    typeToPipelineLayout[PipelineTypes::RAYTRACE] = computeOutput.layout;
    typeToPipeline[PipelineTypes::RAYTRACE] = computeOutput.pipeline;
    computePipelineBuilder.reset();

    // Screen
    std::string vertexShaderPath = shadersPathStr + "\\screen_vertex.spv";
    std::string fragmentShaderPath = shadersPathStr + "\\screen_fragment.spv";
    vkInit::PipelineBuilder pipelineBuilder(device);
    pipelineBuilder.specify_vertex_shader(vertexShaderPath.data());
    pipelineBuilder.specify_fragment_shader(fragmentShaderPath.data());
    pipelineBuilder.specify_swapchain_extent(swapchainExtent); 
    pipelineBuilder.clear_depth_attachment();
    pipelineBuilder.add_descriptor_set_layout(
        typeToFrameSetLayout[PipelineTypes::SCREEN]);
    pipelineBuilder.add_color_attachment(swapchainFormat, 0);
    vkInit::GraphicsPipelineOutBundle output = pipelineBuilder.build();
    typeToPipelineLayout[PipelineTypes::SCREEN] = output.layout;
    typeToRenderPass[PipelineTypes::SCREEN] = output.renderPass;
    typeToPipeline[PipelineTypes::SCREEN] = output.pipeline;
    pipelineBuilder.reset();
}

void Engine::make_framebuffers() {
    vkInit::FrameBufferInput frameBufferInput;
    frameBufferInput.device = device;
    frameBufferInput.typeToRenderPass = typeToRenderPass;
    frameBufferInput.swapchainExtent = swapchainExtent;
    vkInit::make_framebuffers(frameBufferInput, swapchainFrames, debugMode);
}

void Engine::make_frame_resources() {
    vkInit::DescriptorSetLayoutData bindings;

    // Screen
    bindings.count = 1;
    bindings.types.push_back(vk::DescriptorType::eCombinedImageSampler);
    typeToFrameDescriptorPool[PipelineTypes::SCREEN] =
        vkInit::make_descriptor_pool(
            device, static_cast<uint32_t>(swapchainFrames.size()), bindings,
            debugMode);

    // Raytrace
    bindings.types[0] = vk::DescriptorType::eStorageImage;
    typeToFrameDescriptorPool[PipelineTypes::RAYTRACE] =
        vkInit::make_descriptor_pool(device, swapchainFrames.size(), bindings,
                                     debugMode);

    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        // 1 fench for the draw commands
        // 2 semiphores image availability and render finished
        frame.imageAvailable = vkInit::make_semaphore(device, debugMode);
        frame.renderFinished = vkInit::make_semaphore(device, debugMode);
        frame.inFlight = vkInit::make_fence(device, debugMode);
        frame.colorBuffer = new vkImage::StorageImage(physicalDevice, device,
                                                      swapchainExtent.width,
                                                      swapchainExtent.height);
        frame.colorBuffer->initialize(mainCommandBuffer, graphicsQueue);
        frame.make_descriptor_resources();
        frame.typeToDescriptorSet[PipelineTypes::RAYTRACE] =
            vkInit::allocate_descriptor_set(
                device, typeToFrameDescriptorPool[PipelineTypes::RAYTRACE],
                typeToFrameSetLayout[PipelineTypes::RAYTRACE]);
        frame.typeToDescriptorSet[PipelineTypes::SCREEN] =
            vkInit::allocate_descriptor_set(
                device, typeToFrameDescriptorPool[PipelineTypes::SCREEN],
                typeToFrameSetLayout[PipelineTypes::SCREEN]);
        frame.record_write_operations();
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
    make_frame_resources();
}

void Engine::make_assets() {}

void Engine::prepare_scene(vk::CommandBuffer commandBuffer) {}

void Engine::prepare_frame(uint32_t imageIdx, Scene *scene) {
    vkUtil::SwapChainFrame &frame = swapchainFrames[imageIdx];
    frame.write_descriptor_set();
}

void Engine::prepare_to_trace_barrier(vk::CommandBuffer commandBufer,
                                      vk::Image img) {
    vk::ImageSubresourceRange imgSubresourceRange;
    imgSubresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
    imgSubresourceRange.baseMipLevel = 0;
    imgSubresourceRange.levelCount = 1;
    imgSubresourceRange.baseArrayLayer = 0;
    imgSubresourceRange.layerCount = 1;

    vk::ImageMemoryBarrier barrier;
    barrier.oldLayout = vk::ImageLayout::eUndefined;
    barrier.newLayout = vk::ImageLayout::eGeneral;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img;
    barrier.subresourceRange = imgSubresourceRange;

    vk::PipelineStageFlags srcStage, dstStage;
    barrier.srcAccessMask = vk::AccessFlagBits::eNoneKHR;
    srcStage = vk::PipelineStageFlagBits::eTopOfPipe;

    barrier.dstAccessMask = vk::AccessFlagBits::eMemoryWrite;
    dstStage = vk::PipelineStageFlagBits::eComputeShader;

    commandBufer.pipelineBarrier(srcStage, dstStage, vk::DependencyFlags(),
                                 nullptr, nullptr, barrier);
}

void Engine::dispatch_raytrace(vk::CommandBuffer commandBufer,
                               uint32_t imgIdx) {
    commandBufer.bindPipeline(vk::PipelineBindPoint::eCompute,
                              typeToPipeline[PipelineTypes::RAYTRACE]);
    commandBufer.bindDescriptorSets(
        vk::PipelineBindPoint::eCompute,
        typeToPipelineLayout[PipelineTypes::RAYTRACE], 0,
        swapchainFrames[imgIdx].typeToDescriptorSet[PipelineTypes::RAYTRACE],
        nullptr);
    commandBufer.dispatch(static_cast<uint32_t>(swapchainExtent.width / 8),
                          static_cast<uint32_t>(swapchainExtent.height / 8), 1);
}

void Engine::enforce_barrier(vk::CommandBuffer commandBuffer, vk::Image img) {
    vk::ImageSubresourceRange imgSubresourceRange;
    imgSubresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
    imgSubresourceRange.baseMipLevel = 0;
    imgSubresourceRange.levelCount = 1;
    imgSubresourceRange.baseArrayLayer = 0;
    imgSubresourceRange.layerCount = 1;

    vk::ImageMemoryBarrier barrier;
    barrier.oldLayout = vk::ImageLayout::eGeneral;
    barrier.newLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img;
    barrier.subresourceRange = imgSubresourceRange;

    vk::PipelineStageFlags srcStage, dstStage;
    barrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
    srcStage = vk::PipelineStageFlagBits::eComputeShader;

    barrier.dstAccessMask = vk::AccessFlagBits::eNoneKHR;
    dstStage = vk::PipelineStageFlagBits::eTopOfPipe;
    commandBuffer.pipelineBarrier(srcStage, dstStage, vk::DependencyFlags(),
                                  nullptr, nullptr, barrier);
}

void Engine::record_draw_commands_screen(vk::CommandBuffer commandBuffer,
                                         uint32_t imageIdx, Scene *scene) {

    vk::RenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.renderPass = typeToRenderPass[PipelineTypes::SCREEN];
    renderPassInfo.framebuffer =
        swapchainFrames[imageIdx].typeToFrameBuffer[PipelineTypes::SCREEN];
    renderPassInfo.renderArea.offset.x = 0;
    renderPassInfo.renderArea.offset.y = 0;
    renderPassInfo.renderArea.extent = swapchainExtent;

    vk::ClearValue clearColor = {std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f}};
    std::vector<vk::ClearValue> clearValues = {{clearColor}};
    renderPassInfo.clearValueCount = clearValues.size();
    renderPassInfo.pClearValues = clearValues.data();

    commandBuffer.beginRenderPass(&renderPassInfo,
                                  vk::SubpassContents::eInline);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics,
                               typeToPipeline[PipelineTypes::SCREEN]);
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics,
        typeToPipelineLayout[PipelineTypes::SCREEN], 0,
        swapchainFrames[imageIdx].typeToDescriptorSet[PipelineTypes::SCREEN],
        nullptr);
    commandBuffer.draw(6, 1, 0, 0);
    commandBuffer.endRenderPass();
}

void Engine::render(Scene *scene) {
    // check if path clear (i.e. fence)
    device.waitForFences(1, &(swapchainFrames[frameNumber].inFlight), VK_TRUE,
                         UINT64_MAX);
    device.resetFences(1, &(swapchainFrames[frameNumber].inFlight));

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

    prepare_frame(imageIdx, scene);

    // compute raytrace
    vk::CommandBuffer commandBuffer =
        swapchainFrames[frameNumber].commandBuffer;
    commandBuffer.reset();
    vk::CommandBufferBeginInfo beginInfo = {};

    try {
        commandBuffer.begin(beginInfo);
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to begin recording command buffer"
                      << std::endl;
        }
    }

    // grabs the image and transitions it from Undefined to General layout
    prepare_to_trace_barrier(commandBuffer, swapchainFrames[imageIdx].image);
    dispatch_raytrace(commandBuffer, imageIdx);

    // transition it from a General into a ColorAttachmentOptimal layout
    enforce_barrier(commandBuffer, swapchainFrames[imageIdx].image);
    record_draw_commands_screen(commandBuffer, imageIdx, scene);

    try {
        commandBuffer.end();
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to finish recording command buffer"
                      << std::endl;
        }
    }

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
    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        frame.destroy();
    }

    device.destroySwapchainKHR(swapchain);
    device.destroyDescriptorPool(
        typeToFrameDescriptorPool[PipelineTypes::RAYTRACE]);
    device.destroyDescriptorPool(
        typeToFrameDescriptorPool[PipelineTypes::SCREEN]);
}

Engine::~Engine() {
    device.waitIdle();

    if (debugMode) {
        std::cout << "Goodbye see you!\n";
    }

    device.destroyCommandPool(commandPool);

    for (PipelineTypes type : pipelineTypes) {
        device.destroyPipeline(typeToPipeline[type]);
        device.destroyPipelineLayout(typeToPipelineLayout[type]);
        device.destroyRenderPass(typeToRenderPass[type]);
    }

    cleanup_swapchain();

    for (PipelineTypes type : pipelineTypes) {
        device.destroyDescriptorSetLayout(typeToFrameSetLayout[type]);
    }

    device.destroy();

    instance.destroySurfaceKHR(surface);
    instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
    glfwTerminate();
}
