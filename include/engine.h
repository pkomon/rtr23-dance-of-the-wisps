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
        {PipelineTypes::SKY, PipelineTypes::STANDARD}};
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
    vk::DescriptorPool frameDescriptorPool;
    std::unordered_map<PipelineTypes, vk::DescriptorSetLayout>
        typeToMeshSetLayout;
    vk::DescriptorPool meshDescriptorPool;

    // Assets
    VertexMenagerie *meshes;
    std::unordered_map<MeshTypes, vkImage::Texture *> meshTypeToTexture;
    vkImage::CubeMap* cubeMap;
    vkJob::WorkQueue workQueue;
    bool done = false;
    std::vector<std::thread> workers;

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
    void make_worker_threads();
    void make_assets();
    void end_worker_threads();

    void prepare_scene(vk::CommandBuffer commandBuffer);
    void prepare_frame(uint32_t imageIdx, Scene *scene);
    void render_objects(vk::CommandBuffer commandBuffer, MeshTypes meshType,
                        uint32_t &startInstance, uint32_t instanceCount);

    void record_draw_commands_sky(vk::CommandBuffer commandBuffer,
                              uint32_t imageIdx, Scene *scene);
    void record_draw_commands_standard(vk::CommandBuffer commandBuffer,
                              uint32_t imageIdx, Scene *scene);
};