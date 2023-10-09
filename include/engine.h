#pragma once

#include "config.h"
#include "frame.h"
#include "scene.h"
#include "vertex_menagerie.h"

class Engine {
public:
    Engine(int width, int height, GLFWwindow *window, bool debugMode);

    ~Engine();

    void render(Scene *scene);

private:
    // whether to print debug messages in functions
    bool debugMode;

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
    vk::PipelineLayout pipelineLayout;
    vk::RenderPass renderPass;
    vk::Pipeline pipeline;

    // command related variables
    vk::CommandPool commandPool;
    vk::CommandBuffer mainCommandBuffer;

    // synchronization related variables
    int maxFramesInFlight, frameNumber;

    // Descriptor objects
    vk::DescriptorSetLayout descriptorSetLayout;
    vk::DescriptorPool descriptorPool;

    // Assets
    VertexMenagerie *meshes;

    // instance setup
    void make_instance();

    // device setup
    void make_device();
    void make_swapchain();
    void recreate_swapchain();
    void cleanup_swapchain();

    // pipeline setup
    void make_descriptor_set_layout();
    void make_pipeline();

    void finalize_setup();
    void make_framebuffers();
    void make_frame_resources();

    // asset setup
    void make_assets();
    void prepare_scene(vk::CommandBuffer commandBuffer);
    void prepare_frame(uint32_t imageIdx, Scene *scene);

    void record_draw_commands(vk::CommandBuffer commandBuffer,
                              uint32_t imageIdx, Scene *scene);
};