#pragma once

#include "config.h"
#include "frame.h"
#include "image.h"
#include "scene.h"
#include "vertex_menagerie.h"
#include "texture.h"
#include "cubemap.h"
#include "job.h"
#include "worker_thread.h"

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
    std::vector<PipelineTypes> pipelineTypes = {
        {PipelineTypes::RAYTRACE, PipelineTypes::SCREEN}};
    std::unordered_map<PipelineTypes, vk::PipelineLayout> typeToPipelineLayout;
    std::unordered_map<PipelineTypes, vk::RenderPass> typeToRenderPass;
    std::unordered_map<PipelineTypes, vk::Pipeline> typeToPipeline;

    // command related variables
    vk::CommandPool commandPool;
    vk::CommandBuffer mainCommandBuffer;

    // synchronization related variables
    int maxFramesInFlight, frameNumber;

    // Descriptor objects
    std::unordered_map<PipelineTypes, vk::DescriptorSetLayout>
        typeToFrameSetLayout;
    std::unordered_map<PipelineTypes, vk::DescriptorPool> typeToFrameDescriptorPool;
    std::unordered_map<PipelineTypes, vk::DescriptorSetLayout>
        typeToMeshSetLayout;
    vk::DescriptorPool meshDescriptorPool;

    // instance setup
    void make_instance();

    // device setup
    void make_device();
    void make_swapchain();
    void recreate_swapchain();
    void cleanup_swapchain();

    // pipeline setup
    void make_descriptor_set_layouts();
    void make_pipeline();

    void finalize_setup();
    void make_framebuffers();
    void make_frame_resources();

    // asset setup
    void make_assets();

    void prepare_scene(vk::CommandBuffer commandBuffer);
    void prepare_frame(uint32_t imageIdx, Scene *scene);
    void prepare_to_trace_barrier(vk::CommandBuffer commandBufer, vk::Image img);
    void dispatch_raytrace(vk::CommandBuffer commandBufer, uint32_t imgIdx);
    void enforce_barrier(vk::CommandBuffer commandBuffer, vk::Image img);
    void record_draw_commands_screen(vk::CommandBuffer commandBuffer,
                              uint32_t imageIdx, Scene *scene);
};