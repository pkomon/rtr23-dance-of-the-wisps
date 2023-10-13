#include "engine.h"
#include "commands.h"
#include "descriptor.h"
#include "device.h"
#include "framebuffer.h"
#include "instance.h"
#include "logging.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "pipeline.h"
#include "swapchain.h"
#include "sync.h"
#include "texture.h"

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

    make_worker_threads();
    make_assets();
    end_worker_threads();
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
    // Frame descriptor
    vkInit::DescriptorSetLayoutData bindings;

    // Sky: camera vector data
    bindings.count = 1;
    bindings.indices.push_back(0);
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eVertex);

    typeToFrameSetLayout[PipelineTypes::SKY] =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);

    // Standard: camera matrix data
    // binding indices, types, counts and stages for uniform buffer is identical
    // to the sky hence only changing binding count to 2
    bindings.count = 2;

    // object data model transforms
    bindings.indices.push_back(1);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eVertex);

    typeToFrameSetLayout[PipelineTypes::STANDARD] =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);

    // Mesh descriptor
    bindings.count = 1;

    // texture
    bindings.indices[0] = 0;
    bindings.types[0] = vk::DescriptorType::eCombinedImageSampler;
    bindings.counts[0] = 1;
    bindings.stages[0] = vk::ShaderStageFlagBits::eFragment;

    typeToMeshSetLayout[PipelineTypes::SKY] =
        vkInit::make_descriptor_set_layout(device, bindings, debugMode);
    typeToMeshSetLayout[PipelineTypes::STANDARD] =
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

    std::string skyVertexFilePath = shadersPathStr + "\\sky_vertex.spv";
    std::string skyFragmentFilePath = shadersPathStr + "\\sky_fragment.spv";
    std::string vertexFilePath = shadersPathStr + "\\vertex.spv";
    std::string fragmentFilePath = shadersPathStr + "\\fragment.spv";

    // Building Pipeline...
    vkInit::PipelineBuilder pipelineBuilder(device);

    // Sky pipeline
    pipelineBuilder.specify_overwrite(false);
    pipelineBuilder.specify_vertex_shader(skyVertexFilePath.data());
    pipelineBuilder.specify_fragment_shader(skyFragmentFilePath.data());
    pipelineBuilder.specify_swapchain_extent(swapchainExtent);
    pipelineBuilder.clear_depth_attachment();
    pipelineBuilder.add_descriptor_set_layout(
        typeToFrameSetLayout[PipelineTypes::SKY]);
    pipelineBuilder.add_descriptor_set_layout(
        typeToMeshSetLayout[PipelineTypes::SKY]);
    pipelineBuilder.add_color_attachment(swapchainFormat, 0);

    vkInit::GraphicsPipelineOutBundle output = pipelineBuilder.build();
    typeToPipelineLayout[PipelineTypes::SKY] = output.layout;
    typeToRenderPass[PipelineTypes::SKY] = output.renderPass;
    typeToPipeline[PipelineTypes::SKY] = output.pipeline;

    pipelineBuilder.reset();

    // Standard pipeline
    pipelineBuilder.specify_overwrite(true);
    pipelineBuilder.specify_vertex_format(
        vkMesh::getVertexInputBindingDescription(),
        vkMesh::getVertexInputAttributeDescription());
    pipelineBuilder.specify_vertex_shader(vertexFilePath.data());
    pipelineBuilder.specify_fragment_shader(fragmentFilePath.data());
    pipelineBuilder.specify_swapchain_extent(swapchainExtent);
    pipelineBuilder.specify_depth_attachment(swapchainFrames[0].depthFormat, 1);
    pipelineBuilder.add_descriptor_set_layout(
        typeToFrameSetLayout[PipelineTypes::STANDARD]);
    pipelineBuilder.add_descriptor_set_layout(
        typeToMeshSetLayout[PipelineTypes::STANDARD]);
    pipelineBuilder.add_color_attachment(swapchainFormat, 0);

    output = pipelineBuilder.build();
    typeToPipelineLayout[PipelineTypes::STANDARD] = output.layout;
    typeToRenderPass[PipelineTypes::STANDARD] = output.renderPass;
    typeToPipeline[PipelineTypes::STANDARD] = output.pipeline;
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
    bindings.count = 1;
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);
    frameDescriptorPool = vkInit::make_descriptor_pool(
        device, static_cast<uint32_t>(swapchainFrames.size() * 2), bindings,
        debugMode);

    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        // 1 fench for the draw commands
        // 2 semiphores image availability and render finished
        frame.inFlight = vkInit::make_fence(device, debugMode);
        frame.imageAvailable = vkInit::make_semaphore(device, debugMode);
        frame.renderFinished = vkInit::make_semaphore(device, debugMode);

        frame.make_descriptor_resources();

        frame.typeToDescriptorSet[PipelineTypes::SKY] =
            vkInit::allocate_descriptor_set(
                device, frameDescriptorPool,
                typeToFrameSetLayout[PipelineTypes::SKY]);

        frame.typeToDescriptorSet[PipelineTypes::STANDARD] =
            vkInit::allocate_descriptor_set(
                device, frameDescriptorPool,
                typeToFrameSetLayout[PipelineTypes::STANDARD]);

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

    // textures
    std::string texturesPathStr{rootPath.string() + std::string("\\textures")};
    std::string groundPathStr{texturesPathStr + std::string("\\ground.jpg")};
    std::string nonePathStr{texturesPathStr + std::string("\\none.png")};
    std::string skullPathStr{texturesPathStr + std::string("\\skull.png")};

    std::unordered_map<MeshTypes, std::vector<const char *>> typeToFileNames = {
        {MeshTypes::GROUND, {groundPathStr.data()}},
        {MeshTypes::GIRL, {nonePathStr.data()}},
        {MeshTypes::SKULL, {skullPathStr.data()}}};

    // make a descriptor pool
    vkInit::DescriptorSetLayoutData bindings;
    bindings.count = 1;
    bindings.types.push_back(vk::DescriptorType::eCombinedImageSampler);
    uint32_t descPoolSize =
        static_cast<uint32_t>(typeToFileNames.size()) + 1; // +1 for the sky
    meshDescriptorPool =
        vkInit::make_descriptor_pool(device, descPoolSize, bindings, debugMode);

    std::vector<MeshTypes> meshTypes = {
        {MeshTypes::GROUND, MeshTypes::GIRL, MeshTypes::SKULL}};
    std::unordered_map<MeshTypes, vkMesh::ObjMesh> loadedModels;

    for (MeshTypes type : meshTypes) {
        vkImage::TextureInputBundle textureInfo;
        textureInfo.logicalDevice = device;
        textureInfo.physicalDevice = physicalDevice;
        textureInfo.layout = typeToMeshSetLayout[PipelineTypes::STANDARD];
        textureInfo.descriptorPool = meshDescriptorPool;
        textureInfo.fileNames = typeToFileNames[type];

        meshTypeToTexture[type] = new vkImage::Texture();
        loadedModels[type] = vkMesh::ObjMesh();

        workQueue.lock.lock();
        workQueue.add(
            new vkJob::MakeTexture(meshTypeToTexture[type], textureInfo));
        workQueue.add(new vkJob::MakeModel(
            loadedModels[type], modelFileNames[type][0].data(),
            modelFileNames[type][1].data(), preTransforms[type]));
        workQueue.lock.unlock();
    }

    while (true) {

        if (!workQueue.lock.try_lock()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }

        if (workQueue.done()) {
            workQueue.clear();
            workQueue.lock.unlock();
            break;
        }
        workQueue.lock.unlock();
    }

    for (MeshTypes type : meshTypes) {
        meshes->consume(type, loadedModels[type].vertices,
                        loadedModels[type].indices);
    }

    FinalizationData finalizationData;
    finalizationData.logicalDevice = device;
    finalizationData.physicalDevice = physicalDevice;
    finalizationData.queue = graphicsQueue;
    finalizationData.commandBuffer = mainCommandBuffer;
    meshes->finalize(finalizationData);

    vkImage::TextureInputBundle textureInfo;
    textureInfo.commandBuffer = mainCommandBuffer;
    textureInfo.queue = graphicsQueue;
    textureInfo.logicalDevice = device;
    textureInfo.physicalDevice = physicalDevice;
    textureInfo.layout = typeToMeshSetLayout[PipelineTypes::STANDARD];
    textureInfo.descriptorPool = meshDescriptorPool;
    textureInfo.layout = typeToMeshSetLayout[PipelineTypes::SKY];

    auto skyFront = texturesPathStr + std::string("\\sky_front.png");
    auto skyBack = texturesPathStr + std::string("\\sky_back.png");
    auto skyLeft = texturesPathStr + std::string("\\sky_left.png");
    auto skyRight = texturesPathStr + std::string("\\sky_right.png");
    auto skyBottom = texturesPathStr + std::string("\\sky_bottom.png");
    auto skyTop = texturesPathStr + std::string("\\sky_top.png");
    textureInfo.fileNames = {{skyFront.data(), skyBack.data(), skyLeft.data(),
                              skyRight.data(), skyBottom.data(),
                              skyTop.data()}};
    cubeMap = new vkImage::CubeMap(textureInfo);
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
    glm::vec4 forwards = {1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec4 right = {0.0f, -1.0f, 0.0f, 0.0f};
    glm::vec4 vecUp = {0.0f, 0.0f, 1.0f, 0.0f};

    frame.camVectorData.forwards = forwards;
    frame.camVectorData.right = right;
    frame.camVectorData.up = vecUp;

    memcpy(frame.camVectorDataWriteLocation, &(frame.camVectorData),
           sizeof(vkUtil::CameraVectors));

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

    frame.camMatrixData.view = view;
    frame.camMatrixData.projection = projection;
    frame.camMatrixData.viewProjection = projection * view;

    memcpy(frame.camMatrixDataWriteLocation, &(frame.camMatrixData),
           sizeof(vkUtil::CameraMatrices));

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

void Engine::record_draw_commands_sky(vk::CommandBuffer commandBuffer,
                                      uint32_t imageIdx, Scene *scene) {

    vk::RenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.renderPass = typeToRenderPass[PipelineTypes::SKY];
    renderPassInfo.framebuffer =
        swapchainFrames[imageIdx].typeToFrameBuffer[PipelineTypes::SKY];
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
                               typeToPipeline[PipelineTypes::SKY]);
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics,
        typeToPipelineLayout[PipelineTypes::SKY], 0,
        swapchainFrames[imageIdx].typeToDescriptorSet[PipelineTypes::SKY],
        nullptr);

    cubeMap->use(commandBuffer, typeToPipelineLayout[PipelineTypes::SKY]);
    commandBuffer.draw(6, 1, 0, 0);
    commandBuffer.endRenderPass();
}

void Engine::record_draw_commands_standard(vk::CommandBuffer commandBuffer,
                                           uint32_t imageIdx, Scene *scene) {

    vk::RenderPassBeginInfo renderPassInfo = {};
    renderPassInfo.renderPass = typeToRenderPass[PipelineTypes::STANDARD];
    renderPassInfo.framebuffer =
        swapchainFrames[imageIdx].typeToFrameBuffer[PipelineTypes::STANDARD];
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
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics,
                               typeToPipeline[PipelineTypes::STANDARD]);
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics,
        typeToPipelineLayout[PipelineTypes::STANDARD], 0,
        swapchainFrames[imageIdx].typeToDescriptorSet[PipelineTypes::STANDARD],
        nullptr);

    prepare_scene(commandBuffer);

    uint32_t startInstance = 0;
    for (std::pair<MeshTypes, std::vector<glm::vec3>> pair :
         scene->meshTypeToPositions) {
        render_objects(commandBuffer, pair.first, startInstance,
                       pair.second.size());
    }
    commandBuffer.endRenderPass();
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

    vk::CommandBufferBeginInfo beginInfo = {};

    try {
        commandBuffer.begin(beginInfo);
    } catch (vk::SystemError err) {
        if (debugMode) {
            std::cout << "Failed to begin recording command buffer"
                      << std::endl;
        }
    }

    // render to the image
    record_draw_commands_sky(commandBuffer, imageIdx, scene);
    record_draw_commands_standard(commandBuffer, imageIdx, scene);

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
    device.destroyDescriptorPool(frameDescriptorPool);
}

void Engine::render_objects(vk::CommandBuffer commandBuffer, MeshTypes meshType,
                            uint32_t &startInstance, uint32_t instanceCount) {
    int indexCount = meshes->indexCounts.find(meshType)->second;
    int firstIndex = meshes->firstIndices.find(meshType)->second;
    meshTypeToTexture[meshType]->use(
        commandBuffer, typeToPipelineLayout[PipelineTypes::STANDARD]);
    commandBuffer.drawIndexed(indexCount, instanceCount, firstIndex, 0,
                              startInstance);
    startInstance += instanceCount;
}

void Engine::make_worker_threads() {
    done = false;
    size_t threadCount = std::thread::hardware_concurrency() - 1;

    workers.reserve(threadCount);
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    for (size_t i = 0; i < threadCount; ++i) {
        vk::CommandBuffer commandBuffer =
            vkInit::make_command_buffer(commandBufferInput, debugMode);
        workers.push_back(std::thread(vkJob::WorkerThread(
            workQueue, done, commandBuffer, graphicsQueue)));
    }
}

void Engine::end_worker_threads() {
    done = true;
    size_t threadCount = std::thread::hardware_concurrency() - 1;

    for (size_t i = 0; i < threadCount; ++i) {
        workers[i].join(); // wait all threads to be done
    }
    std::cout << "Threads ended successfully." << std::endl;
    workers.clear();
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
        device.destroyDescriptorSetLayout(typeToMeshSetLayout[type]);
    }

    device.destroyDescriptorPool(meshDescriptorPool);

    delete meshes;

    for (const auto &[meshType, texture] : meshTypeToTexture) {
        delete texture;
    }
    delete cubeMap;

    device.destroy();
    instance.destroySurfaceKHR(surface);
    instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
    glfwTerminate();
}
