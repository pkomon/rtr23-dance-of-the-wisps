#pragma once

#include "config.h"
#include "image.h"
#include "obj_mesh.h"
#include "texture.h"

namespace vkJob {

    enum class JobStatus { PENDING, IN_PROGRESS, COMPLETE };

    class Job {
    public:
        JobStatus status = JobStatus::PENDING;
        Job *next = nullptr;
        virtual void execute(vk::CommandBuffer commandBuffer,
                             vk::Queue queue) = 0;
    };

    class MakeModel : public Job {
    public:
        const char *objFilePath;
        const char *mtlFilePath;
        glm::mat4 preTransform;
        vkMesh::ObjMesh &mesh;

        MakeModel(vkMesh::ObjMesh &mesh, const char *objFilePath,
                  const char *mtlFilePath, glm::mat4 preTransform);

        virtual void execute(vk::CommandBuffer commandBuffer,
                             vk::Queue queue) final;
    };

    class MakeTexture : public Job {
    public:
        vkImage::TextureInputBundle textureInfo;
        vkImage::Texture *texture;

        MakeTexture(vkImage::Texture *texture,
                    vkImage::TextureInputBundle textureInfo);

        virtual void execute(vk::CommandBuffer commandBuffer,
                             vk::Queue queue) final;
    };

    class WorkQueue {
    public:
        std::mutex lock;
        Job* first = nullptr, *last = nullptr;
        size_t length = 0;

        void add(Job* job);
        Job* get_next();
        void clear();
        bool done();
    };

}