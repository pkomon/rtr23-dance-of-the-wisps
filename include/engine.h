#pragma once

#include "config.h"
#include "frame.h"
#include "image.h"
#include "job.h"
#include "scene.h"

class Engine {
public:
    Engine(GLFWwindow *window, std::unique_ptr<Scene> scene);

    ~Engine();

    void render();

private:
    // glfw window parameters
    int width;
    int height;
    GLFWwindow *window;

    // vulkan instance related variables
    vk::Instance instance{nullptr};
    vk::DebugUtilsMessengerEXT debugMessenger{nullptr};
    vk::DispatchLoaderDynamic dldi;
    vk::SurfaceKHR surface;

    // device related variables
    vk::PhysicalDevice physicalDevice{nullptr};
    vk::Device device{nullptr};
    vk::Queue graphicsQueue{nullptr};
    vk::Queue presentQueue{nullptr};
    vk::SwapchainKHR swapchain;
    std::vector<vkUtil::SwapChainFrame> swapchainFrames;
    vk::Format swapchainFormat;
    vk::Extent2D swapchainExtent;

    // pipeline related variables
    const std::vector<PipelineTypes> pipelineTypes = {
        {PipelineTypes::RAYTRACE}};
    const std::vector<DescriptorSetTypes> descriptorSetTypes = {
        {DescriptorSetTypes::RAYTRACE_SET_0},
        {DescriptorSetTypes::RAYTRACE_SET_1}};
    std::unordered_map<PipelineTypes, vk::PipelineLayout> typeToPipelineLayout;
    std::unordered_map<PipelineTypes, vk::Pipeline> typeToPipeline;

    // command related variables
    vk::CommandPool commandPool;
    vk::CommandBuffer mainCommandBuffer;

    // synchronization related variables
    int maxFramesInFlight, frameNumber;

    // Descriptor objects
    std::unordered_map<DescriptorSetTypes, vk::DescriptorSetLayout>
        typeToFrameSetLayout;
    std::unordered_map<DescriptorSetTypes, vk::DescriptorPool>
        typeToFrameDescriptorPool;
    vk::DescriptorSet texturesDescSet;

    // assets
    std::unique_ptr<Scene> scene;
    std::set<int> loadedImageIndices;
    std::unordered_map<size_t, vkImage::Texture *> meshIdToTexture;

    // instance setup
    void makeInstance();

    // device setup
    void makeDevice();
    void makeSwapchain();
    void recreateSwapchain();
    void cleanSwapchain();

    // pipeline setup
    void makeDescriptorSetLayouts();
    void makePipeline();
    void finalizeSetup();
    void makeFrameResources();

    // asset setup
    void makeAssets();
    void prepareTextures();

    void prepareScene(vk::CommandBuffer commandBuffer);
    void prepareFrame(uint32_t imageIdx);
    void prepareRaytrace(vk::CommandBuffer commandBuffer, vk::Image img);
    void dispatchRaytrace(vk::CommandBuffer commandBuffer, uint32_t imgIdx);
    void preparePresent(vk::CommandBuffer commandBuffer, vk::Image img);
};