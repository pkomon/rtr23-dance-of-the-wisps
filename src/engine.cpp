#include "engine.h"
#include "instance.h"
#include "device.h"
#include "swapchain.h"
#include "pipeline.h"
#include "framebuffer.h"
#include "commands.h"
#include "sync.h"
#include "descriptor.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "logging.h"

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

        frame.make_depth_resources();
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
    bindings.count = 2;

    // Frame descriptor
    // camera data
    bindings.indices.push_back(0);
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eVertex);

    // object data model transforms
    bindings.indices.push_back(1);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eVertex);

    frameSetLayout =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);

    // Mesh descriptor
    bindings.count = 1;

    // texture
    bindings.indices[0] = 0;
    bindings.types[0] = vk::DescriptorType::eCombinedImageSampler;
    bindings.counts[0] = 1;
    bindings.stages[0] = vk::ShaderStageFlagBits::eFragment;

    meshSetLayout =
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

    std::string vertexFilePath = shadersPathStr + "\\vertex.spv";
    std::string fragmentFilePath = shadersPathStr + "\\fragment.spv";

    vkInit::PipelineBuilder pipelineBuilder(device);
    pipelineBuilder.specify_vertex_format(
        vkMesh::getVertexInputBindingDescription(),
        vkMesh::getVertexInputAttributeDescription());
    pipelineBuilder.specify_vertex_shader(vertexFilePath.data());
    pipelineBuilder.specify_fragment_shader(fragmentFilePath.data());
    pipelineBuilder.specify_swapchain_extent(swapchainExtent);
    pipelineBuilder.specify_depth_attachment(swapchainFrames[0].depthFormat, 1);
    pipelineBuilder.add_descriptor_set_layout(frameSetLayout);
    pipelineBuilder.add_descriptor_set_layout(meshSetLayout);
    pipelineBuilder.add_color_attachment(swapchainFormat, 0);
    vkInit::GraphicsPipelineOutBundle output = pipelineBuilder.build();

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

void Engine::make_frame_resources() {
    vkInit::DescriptorSetLayoutData bindings;
    bindings.count = 1;
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);
    frameDescriptorPool = vkInit::make_descriptor_pool(
        device, static_cast<uint32_t>(swapchainFrames.size()), bindings,
        debugMode);

    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        // 1 fench for the draw commands
        // 2 semiphores image availability and render finished
        frame.inFlight = vkInit::make_fence(device, debugMode);
        frame.imageAvailable = vkInit::make_semaphore(device, debugMode);
        frame.renderFinished = vkInit::make_semaphore(device, debugMode);

        frame.make_descriptor_resources();
        frame.descriptorSet = vkInit::allocate_descriptor_set(
            device, frameDescriptorPool, frameSetLayout);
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

void Engine::make_assets() {
    meshes = new VertexMenagerie();

    const auto rootPath =
        std::filesystem::current_path(); // this should be root
    std::string modelsPathStr{rootPath.string() + std::string("\\models")};

    std::unordered_map<MeshTypes, std::vector<std::string>> modelFileNames = {
        {MeshTypes::GROUND,
         {modelsPathStr + "\\ground.obj", modelsPathStr + "\\ground.mtl"}},
        {MeshTypes::GIRL,
         {modelsPathStr + "\\girl.obj", modelsPathStr + "\\girl.mtl"}},
        {MeshTypes::SKULL,
         {modelsPathStr + "\\skull.obj", modelsPathStr + "\\skull.mtl"}},
    };

    std::unordered_map<MeshTypes, glm::mat4> preTransforms = {
        {MeshTypes::GROUND, glm::mat4(1.0f)},
        {MeshTypes::GIRL, glm::rotate(glm::mat4(1.0f), glm::radians(180.0f),
                                      glm::vec3(0.0f, 0.0f, 1.0f))},
        {MeshTypes::SKULL, glm::mat4(1.0f)},
    };

    for (std::pair<MeshTypes, std::vector<std::string>> pair : modelFileNames) {
        vkMesh::ObjMesh model(pair.second[0].data(), pair.second[1].data(),
                              preTransforms[pair.first]);
        meshes->consume(pair.first, model.vertices, model.indices);
    }

    FinalizationData finalizationData;
    finalizationData.logicalDevice = device;
    finalizationData.physicalDevice = physicalDevice;
    finalizationData.queue = graphicsQueue;
    finalizationData.commandBuffer = mainCommandBuffer;
    meshes->finalize(finalizationData);

    // textures
    std::string texturesPathStr{rootPath.string() + std::string("\\textures")};
    std::string groundPathStr{texturesPathStr + std::string("\\ground.jpg")};
    std::string nonePathStr{texturesPathStr + std::string("\\none.png")};
    std::string skullPathStr{texturesPathStr + std::string("\\skull.png")};

    std::unordered_map<MeshTypes, const char *> filenames = {
        {MeshTypes::GROUND, groundPathStr.data()},
        {MeshTypes::GIRL, nonePathStr.data()},
        {MeshTypes::SKULL, skullPathStr.data()}};

    // make a descriptor pool
    vkInit::DescriptorSetLayoutData bindings;
    bindings.count = 1;
    bindings.types.push_back(vk::DescriptorType::eCombinedImageSampler);
    meshDescriptorPool = vkInit::make_descriptor_pool(
        device, static_cast<uint32_t>(filenames.size()), bindings, debugMode);

    vkImage::TextureInputBundle textureInfo;
    textureInfo.commandBuffer = mainCommandBuffer;
    textureInfo.queue = graphicsQueue;
    textureInfo.logicalDevice = device;
    textureInfo.physicalDevice = physicalDevice;
    textureInfo.layout = meshSetLayout;
    textureInfo.descriptorPool = meshDescriptorPool;

    for (const auto &[object, fileName] : filenames) {
        textureInfo.fileName = fileName;
        meshTypeToTexture[object] = new vkImage::Texture(textureInfo);
    }
}

void Engine::prepare_scene(vk::CommandBuffer commandBuffer) {
    vk::Buffer vertexBuffers[] = {meshes->vertexBuffer.vkBuffer};
    vk::DeviceSize offsets[] = {0};
    commandBuffer.bindVertexBuffers(0, 1, vertexBuffers, offsets);
    commandBuffer.bindIndexBuffer(meshes->indexBuffer.vkBuffer, 0,
                                  vk::IndexType::eUint32);
}

void Engine::prepare_frame(uint32_t imageIdx, Scene *scene) {
    vkUtil::SwapChainFrame &frame = swapchainFrames[imageIdx];

    // camera related preperation
    glm::vec3 eye = {0.0f, 0.0f, 1.0f};
    glm::vec3 center = {1.0f, 0.0f, 1.0f};
    glm::vec3 up = {0.0f, 0.0f, 1.0f};
    glm::mat4 view = glm::lookAt(eye, center, up);

    glm::mat4 projection =
        glm::perspective(glm::radians(45.0f),
                         static_cast<float>(swapchainExtent.width) /
                             static_cast<float>(swapchainExtent.height),
                         0.1f, 100.0f);
    projection[1][1] *= -1; // difference between openGL vs vulkan coord. sys.

    frame.cameraData.view = view;
    frame.cameraData.projection = projection;
    frame.cameraData.viewProjection = projection * view;

    memcpy(frame.cameraDataWriteLocation, &(frame.cameraData),
           sizeof(vkUtil::CameraData));

    // model transform related preperation
    size_t i = 0;
    for (std::pair<MeshTypes, std::vector<glm::vec3>> pair :
         scene->meshTypeToPositions) {
        for (glm::vec3 &position : pair.second) {
            frame.modelTransforms[i++] =
                glm::translate(glm::mat4(1.0f), position);
        }
    }
    memcpy(frame.modelBufferWriteLocation, frame.modelTransforms.data(),
           i * sizeof(glm::mat4));

    frame.write_descriptor_set();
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

    vk::ClearValue clearColor = {std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f}};
    vk::ClearValue clearDepth;
    clearDepth.depthStencil = vk::ClearDepthStencilValue({1.0f, 0});
    std::vector<vk::ClearValue> clearValues = {{clearColor, clearDepth}};
    renderPassInfo.clearValueCount = clearValues.size();
    renderPassInfo.pClearValues = clearValues.data();

    commandBuffer.beginRenderPass(&renderPassInfo,
                                  vk::SubpassContents::eInline);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics, pipelineLayout, 0,
        swapchainFrames[imageIdx].descriptorSet, nullptr);

    prepare_scene(commandBuffer);

    uint32_t startInstance = 0;
    for (std::pair<MeshTypes, std::vector<glm::vec3>> pair :
         scene->meshTypeToPositions) {
        render_objects(commandBuffer, pair.first, startInstance,
                       pair.second.size());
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

    prepare_frame(imageIdx, scene);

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
    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        frame.destroy();
    }

    device.destroySwapchainKHR(swapchain);
    device.destroyDescriptorPool(frameDescriptorPool);
}

void Engine::render_objects(vk::CommandBuffer commandBuffer, MeshTypes meshType,
                            uint32_t &startInstance, uint32_t instanceCount) {
    int indexCount = meshes->indexCounts.find(meshType)->second;
    int firstIndex = meshes->firstIndices.find(meshType)->second;
    meshTypeToTexture[meshType]->use(commandBuffer, pipelineLayout);
    commandBuffer.drawIndexed(indexCount, instanceCount, firstIndex, 0,
                              startInstance);
    startInstance += instanceCount;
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
    device.destroyDescriptorSetLayout(frameSetLayout);
    device.destroyDescriptorSetLayout(meshSetLayout);
    device.destroyDescriptorPool(meshDescriptorPool);

    delete meshes;

    for (const auto &[meshType, texture] : meshTypeToTexture) {
        delete texture;
    }

    device.destroy();
    instance.destroySurfaceKHR(surface);
    instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
    glfwTerminate();
}
