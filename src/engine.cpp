#include "engine.h"
#include "commands.h"
#include "compute_pipeline.h"
#include "descriptor.h"
#include "device.h"
#include "instance.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "swapchain.h"
#include "sync.h"
#include <vulkan/vk_enum_string_helper.h>

Engine::Engine(GLFWwindow *window, std::unique_ptr<Scene> scene)
    : window(window), scene(std::move(scene)) {
    this->scene->validateScene();

    makeInstance();
    makeDevice();
    makeDescriptorSetLayouts();
    makePipeline();
    finalizeSetup();
    makeAssets();
}

void Engine::makeInstance() {
    instance = vkInit::makeInstance("ID Tech 12");
    dldi = vk::DispatchLoaderDynamic(instance, vkGetInstanceProcAddr);

    VkSurfaceKHR c_style_surface;
    if (glfwCreateWindowSurface(instance, window, nullptr, &c_style_surface) !=
        VK_SUCCESS) {
        throw std::runtime_error(
            "Failed to abstract the glfw surface for Vulkan.\n");
    }

    surface = c_style_surface;
}

void Engine::makeDevice() {
    physicalDevice = vkInit::choosePhysicalDevice(instance);
    device = vkInit::createLogicalDevice(physicalDevice, surface);
    std::array<vk::Queue, 2> queues =
        vkInit::getQueues(physicalDevice, device, surface);
    graphicsQueue = queues[0];
    presentQueue = queues[1];
    makeSwapchain();
    frameNumber = 0;
}

void Engine::makeSwapchain() {
    vkInit::SwapChainBundle bundle =
        vkInit::createSwapchain(device, physicalDevice, surface, width, height);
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

void Engine::recreateSwapchain() {
    // stall the windowing library until we have valid width
    // TODO move this to class App eventually, engine should not depend on the
    // window library used
    width = 0, height = 0;
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }

    device.waitIdle();

    cleanSwapchain();
    makeSwapchain();
    makeFrameResources();

    // recreate command buffers for each frame
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    vkInit::makeFrameCommandBuffers(commandBufferInput);
}

void Engine::makeDescriptorSetLayouts() {
    vkInit::DescriptorSetLayoutData bindings;
    bindings.count = 9;

    // color buffer
    bindings.indices.push_back(0);
    bindings.types.push_back(vk::DescriptorType::eStorageImage);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // triangle buffer
    bindings.indices.push_back(1);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // scene data
    bindings.indices.push_back(2);
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // triangle index buffer
    bindings.indices.push_back(3);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // (bottom level) bvh node buffer
    bindings.indices.push_back(4);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // (top level) bvh node buffer
    bindings.indices.push_back(5);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // ObjMesh index buffer
    bindings.indices.push_back(6);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // top level leaf nodes buffer
    bindings.indices.push_back(7);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    // emitter buffer
    bindings.indices.push_back(8);
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);
    bindings.counts.push_back(1);
    bindings.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_0] =
        vkInit::makeDescriptorSetLayout(device, bindings);

    // textures buffer
    vkInit::DescriptorSetLayoutData bindings2;

    bindings2.count = 1;
    bindings2.indices.push_back(0);
    bindings2.types.push_back(vk::DescriptorType::eCombinedImageSampler);
    bindings2.counts.push_back(MAX_TEXTURES);
    bindings2.stages.push_back(vk::ShaderStageFlagBits::eCompute);

    typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_1] =
        vkInit::makeDescriptorSetLayout(device, bindings2);
}

void Engine::makePipeline() {
    // current path should be project root
    const auto currentPath = std::filesystem::current_path();
    const std::string buildPathStr{currentPath.string() +
                                   std::string("\\build")};
    checkDirectoryExist(buildPathStr);
    const std::string computeShaderPath = buildPathStr + "\\raytracer.spv";
    checkFileExist(computeShaderPath);

    // Compute: Raytrace
    vkInit::ComputePipelineBuilder computePipelineBuilder(device);
    computePipelineBuilder.specifyComputeShader(computeShaderPath);
    computePipelineBuilder.addDescriptorSetLayout(
        typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_0]);
    computePipelineBuilder.addDescriptorSetLayout(
        typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_1]);

    vkInit::ComputePipelineOutBundle computeOutput =
        computePipelineBuilder.build();
    typeToPipelineLayout[PipelineTypes::RAYTRACE] = computeOutput.layout;
    typeToPipeline[PipelineTypes::RAYTRACE] = computeOutput.pipeline;
    computePipelineBuilder.reset();
}

void Engine::makeFrameResources() {
    vkInit::DescriptorSetLayoutData bindings;
    bindings.count = 9;

    // color buffer
    bindings.types.push_back(vk::DescriptorType::eStorageImage);

    // triangle buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // scene data
    bindings.types.push_back(vk::DescriptorType::eUniformBuffer);

    // triangle index buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // (bottom level) bvh node buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // (top level) bvh node buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // ObjMesh index buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // top level leaf nodes buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    // emitter buffer
    bindings.types.push_back(vk::DescriptorType::eStorageBuffer);

    typeToFrameDescriptorPool[DescriptorSetTypes::RAYTRACE_SET_0] =
        vkInit::makeDescriptorPool(device, swapchainFrames.size(), bindings);

    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        // 1 fench for the draw commands
        // 2 semiphores image availability and render finished
        frame.imageAvailable = vkInit::makeSemaphore(device);
        frame.renderFinished = vkInit::makeSemaphore(device);
        frame.inFlight = vkInit::makeFence(device);

        const StaticSceneData &staticSceneData = scene->getStaticSceneData();
        frame.makeDescriptorResources(
            device, physicalDevice,
            staticSceneData.triangles.size() * sizeof(Triangle),
            staticSceneData.triangleIndices.size() * sizeof(uint32_t),
            staticSceneData.bottomLevelBVH.size() * sizeof(LinearBVHNode),
            staticSceneData.topLevelBVH.size() * sizeof(LinearBVHNode),
            staticSceneData.objMeshIndices.size() * sizeof(uint32_t),
            staticSceneData.graphicsObjectIdToTopLevelLeafNode.size() *
                sizeof(TopLevelLeafNode),
            staticSceneData.emitterData.size() * sizeof(EmitterData));
        frame.typeToDescriptorSet[DescriptorSetTypes::RAYTRACE_SET_0] =
            vkInit::allocateDescriptorSet(
                device,
                typeToFrameDescriptorPool[DescriptorSetTypes::RAYTRACE_SET_0],
                typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_0]);
        frame.recordWriteOperations();
    }

    // prepare texture resources
    if (scene->getTextures().size() != MAX_TEXTURES) {
        scene->addDefaultTextures();
    }

    // make a descriptor pool for textures
    vkInit::DescriptorSetLayoutData textureBindings;
    textureBindings.count = MAX_TEXTURES;
    textureBindings.types.reserve(MAX_TEXTURES);
    for (int i = 0; i < MAX_TEXTURES; ++i) {
        textureBindings.types.push_back(
            vk::DescriptorType::eCombinedImageSampler);
    }
    typeToFrameDescriptorPool[DescriptorSetTypes::RAYTRACE_SET_1] =
        vkInit::makeDescriptorPool(device, MAX_TEXTURES, textureBindings);
}

void Engine::finalizeSetup() {
    // 1. Command pool
    commandPool = vkInit::makeCommandPool(device, physicalDevice, surface);

    // 2. Command buffers
    vkInit::CommandBufferInputChunk commandBufferInput = {device, commandPool,
                                                          swapchainFrames};
    mainCommandBuffer = vkInit::makeCommandBuffer(commandBufferInput);
    vkInit::makeFrameCommandBuffers(commandBufferInput);

    // 3. synch structures
    makeFrameResources();
}

void Engine::makeAssets() {
    prepareTextures();

    for (int i = 0; i < maxFramesInFlight; i++) {
        prepareFrame(i);
    }
}

void Engine::prepareTextures() {
    if (!textures.empty()) {
        // then the textures are already prepared
        return;
    }

    vkImage::TextureInputBundle textureInfo;
    textureInfo.commandBuffer = mainCommandBuffer;
    textureInfo.queue = graphicsQueue;
    textureInfo.logicalDevice = device;
    textureInfo.physicalDevice = physicalDevice;
    textureInfo.layout =
        typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_1];
    textureInfo.descriptorPool =
        typeToFrameDescriptorPool[DescriptorSetTypes::RAYTRACE_SET_1];

    std::vector<vk::DescriptorImageInfo> descImgInfos;
    descImgInfos.reserve(MAX_TEXTURES);

    for (const auto &textureData : scene->getTextures()) {
        textureData->load();
        textures.push_back(new vkImage::Texture(textureInfo, *textureData));
        descImgInfos.push_back(textures.back()->makeDescriptorImageInfo());
    }

    texturesDescSet = vkInit::allocateDescriptorSet(
        device, typeToFrameDescriptorPool[DescriptorSetTypes::RAYTRACE_SET_1],
        typeToFrameSetLayout[DescriptorSetTypes::RAYTRACE_SET_1]);

    vk::WriteDescriptorSet descWrite;
    descWrite.dstSet = texturesDescSet;
    descWrite.dstBinding = 0;
    descWrite.dstArrayElement = 0;
    descWrite.descriptorType = vk::DescriptorType::eCombinedImageSampler;
    descWrite.descriptorCount = MAX_TEXTURES;
    descWrite.pImageInfo = descImgInfos.data();

    device.updateDescriptorSets(descWrite, nullptr);
}

void Engine::prepareScene(vk::CommandBuffer commandBuffer) {}

void Engine::prepareFrame(uint32_t imageIdx) {
    vkUtil::SwapChainFrame &frame = swapchainFrames[imageIdx];

    const StaticSceneData &staticSceneData = scene->getStaticSceneData();

    // Trying to copy storage buffers once (not really neat but such is life)
    if (!loadedImageIndices.contains(imageIdx)) {

        // copy triangles
        frame.triangleBuffer.copyMemory(
            (void *)staticSceneData.triangles.data(),
            staticSceneData.triangles.size() * sizeof(Triangle));

        // copy triangle indices
        frame.triangleIndexBuffer.copyMemory(
            (void *)staticSceneData.triangleIndices.data(),
            staticSceneData.triangleIndices.size() * sizeof(uint32_t));

        // copy bottom level bvh nodes
        frame.bottomLevelBVHBuffer.copyMemory(
            (void *)staticSceneData.bottomLevelBVH.data(),
            staticSceneData.bottomLevelBVH.size() * sizeof(LinearBVHNode));

        // copy emitter data
        frame.emitterDataBuffer.copyMemory(
            (void *)staticSceneData.emitterData.data(),
            staticSceneData.emitterData.size() * sizeof(EmitterData));

        loadedImageIndices.insert(imageIdx);
    }

    // update DynamicSceneData every frame (hmm...)
    scene->update();

    // copy scene data
    frame.sceneBuffer.copyMemory((const void *)&scene->getDynamicSceneData(),
                                 sizeof(DynamicSceneData));

    // copy top level bvh nodes
    frame.topLevelBVHBuffer.copyMemory(
        (void *)staticSceneData.topLevelBVH.data(),
        staticSceneData.topLevelBVH.size() * sizeof(LinearBVHNode));

    // copy ObjMesh indices
    frame.objMeshIndexBuffer.copyMemory(
        (void *)staticSceneData.objMeshIndices.data(),
        staticSceneData.objMeshIndices.size() * sizeof(uint32_t));

    // copy top level leaf nodes
    std::vector<TopLevelLeafNode> topLevelLeafNodes;
    for (auto pair : staticSceneData.graphicsObjectIdToTopLevelLeafNode) {
        topLevelLeafNodes.push_back(pair.second);
    }
    frame.topLevelLeafNodesBuffer.copyMemory((void *)topLevelLeafNodes.data(),
                                             topLevelLeafNodes.size() *
                                                 sizeof(TopLevelLeafNode));

    frame.writeDescriptorSet();
}

void Engine::prepareRaytrace(vk::CommandBuffer commandBuffer, vk::Image img) {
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

    commandBuffer.pipelineBarrier(srcStage, dstStage, vk::DependencyFlags(),
                                  nullptr, nullptr, barrier);
}

void Engine::dispatchRaytrace(vk::CommandBuffer commandBuffer,
                              uint32_t imgIdx) {
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute,
                               typeToPipeline[PipelineTypes::RAYTRACE]);
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eCompute,
        typeToPipelineLayout[PipelineTypes::RAYTRACE], 0,
        swapchainFrames[imgIdx]
            .typeToDescriptorSet[DescriptorSetTypes::RAYTRACE_SET_0],
        nullptr);

    // bind textures
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eCompute,
        typeToPipelineLayout[PipelineTypes::RAYTRACE], 1, texturesDescSet,
        nullptr);

    commandBuffer.dispatch(static_cast<uint32_t>(swapchainExtent.width / 8),
                           static_cast<uint32_t>(swapchainExtent.height / 8),
                           1);
}

void Engine::preparePresent(vk::CommandBuffer commandBuffer, vk::Image img) {
    vk::ImageSubresourceRange imgSubresourceRange;
    imgSubresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
    imgSubresourceRange.baseMipLevel = 0;
    imgSubresourceRange.levelCount = 1;
    imgSubresourceRange.baseArrayLayer = 0;
    imgSubresourceRange.layerCount = 1;

    vk::ImageMemoryBarrier barrier;
    barrier.oldLayout = vk::ImageLayout::eGeneral;
    barrier.newLayout = vk::ImageLayout::ePresentSrcKHR;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img;
    barrier.subresourceRange = imgSubresourceRange;

    vk::PipelineStageFlags srcStage, dstStage;
    barrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
    srcStage = vk::PipelineStageFlagBits::eComputeShader;

    barrier.dstAccessMask = vk::AccessFlagBits::eNoneKHR;
    dstStage = vk::PipelineStageFlagBits::eBottomOfPipe;
    commandBuffer.pipelineBarrier(srcStage, dstStage, vk::DependencyFlags(),
                                  nullptr, nullptr, barrier);
}

void Engine::render() {
    // check if path clear (i.e. fence)
    auto fenceResult = device.waitForFences(
        1, &(swapchainFrames[frameNumber].inFlight), VK_TRUE, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        // very strange... cannot even throw a runtime error if this happens
        // that's why we are showing a message and exiting... very strange.
        const auto vkResultStr =
            std::string(string_VkResult(VkResult(fenceResult)));
        std::string msg = "Failed at waiting for fences! ";
        msg = "GPU has encountered an unrecoverable error.";
        msg += "Error type: " + vkResultStr + ". Exiting...";
        std::cout << msg << std::endl;
        exit(0);
    }

    fenceResult =
        device.resetFences(1, &(swapchainFrames[frameNumber].inFlight));
    if (fenceResult != vk::Result::eSuccess) {
        const auto vkResultStr =
            std::string(string_VkResult(VkResult(fenceResult)));
        std::string msg = "Failed at resetting fences! ";
        msg = "GPU has encountered an unrecoverable error.";
        msg += "Error type: " + vkResultStr + ". Exiting...";
        std::cout << msg << std::endl;
        exit(0);
    }

    // grab image from swapchain
    uint32_t imageIdx;
    try {
        vk::ResultValue acquireImg = device.acquireNextImageKHR(
            swapchain, UINT64_MAX, swapchainFrames[frameNumber].imageAvailable,
            nullptr);
        imageIdx = acquireImg.value;
    } catch (vk::OutOfDateKHRError err) {
        recreateSwapchain();
        return;
    } catch (vk::IncompatibleDisplayKHRError error) {
        recreateSwapchain();
        return;
    } catch (vk::SystemError err) {
        std::cout << "Failed to acquire swapchain image!" << std::endl;
    }

    prepareTextures();
    prepareFrame(imageIdx);

    // compute raytrace
    vk::CommandBuffer commandBuffer =
        swapchainFrames[frameNumber].commandBuffer;
    commandBuffer.reset();
    vk::CommandBufferBeginInfo beginInfo = {};

    try {
        commandBuffer.begin(beginInfo);
    } catch (vk::SystemError err) {
        throw std::runtime_error("Failed to begin recording command buffer!");
    }

    // grabs the image and transitions it from Undefined to General layout
    prepareRaytrace(commandBuffer, swapchainFrames[imageIdx].image);
    dispatchRaytrace(commandBuffer, imageIdx);
    // transition it from a General into a PresentSrcKHR layout
    preparePresent(commandBuffer, swapchainFrames[imageIdx].image);

    try {
        commandBuffer.end();
    } catch (vk::SystemError err) {
        throw std::runtime_error("Failed to finish recording command buffer");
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
        throw std::runtime_error("Failed to submit draw command buffer");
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
        recreateSwapchain();
        return;
    }

    // update number of renders
    scene->getDynamicSceneData().numStillRenders++;

    // limiting to maxFramesInFlight
    frameNumber = (frameNumber + 1) % maxFramesInFlight;
}

void Engine::cleanSwapchain() {
    for (vkUtil::SwapChainFrame &frame : swapchainFrames) {
        frame.destroy();
    }

    device.destroySwapchainKHR(swapchain);
    for (DescriptorSetTypes type : descriptorSetTypes) {
        device.destroyDescriptorPool(typeToFrameDescriptorPool[type]);
    }

    scene->getDynamicSceneData().numStillRenders = 0;
    loadedImageIndices.clear();
    for (const auto &texture : textures) {
        delete texture;
    }
    textures.clear();
}

Engine::~Engine() {
    device.waitIdle();

    device.destroyCommandPool(commandPool);

    for (PipelineTypes type : pipelineTypes) {
        device.destroyPipeline(typeToPipeline[type]);
        device.destroyPipelineLayout(typeToPipelineLayout[type]);
    }

    cleanSwapchain();

    for (DescriptorSetTypes type : descriptorSetTypes) {
        device.destroyDescriptorSetLayout(typeToFrameSetLayout[type]);
    }

    device.destroy();

    instance.destroySurfaceKHR(surface);
    // instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
    instance.destroy();
}
