#include "job.h"

vkJob::MakeModel::MakeModel(vkMesh::ObjMesh &mesh, const char *objFilePath,
                            const char *mtlFilePath, glm::mat4 preTransform)
    : mesh(mesh) {
    this->objFilePath = objFilePath;
    this->mtlFilePath = mtlFilePath;
    this->preTransform = preTransform;
}

void vkJob::MakeModel::execute(vk::CommandBuffer commandBuffer,
                               vk::Queue queue) {
    mesh.load(objFilePath, mtlFilePath, preTransform);
    status = JobStatus::COMPLETE;
}

vkJob::MakeTexture::MakeTexture(vkImage::Texture *texture,
                                vkImage::TextureInputBundle textureInfo) {
    this->texture = texture;
    this->textureInfo = textureInfo;
}

void vkJob::MakeTexture::execute(vk::CommandBuffer commandBuffer,
                                 vk::Queue queue) {
    textureInfo.commandBuffer = commandBuffer;
    textureInfo.queue = queue;
    texture->load(textureInfo);
    status = JobStatus::COMPLETE;
}

void vkJob::WorkQueue::add(Job *job) {
    if (length == 0) {
        first = job;
        last = job;
    } else {
        last->next = job;
        last = job;
    }

    length += 1;
}

vkJob::Job *vkJob::WorkQueue::get_next() {
    if (length == 0) {
        return nullptr;
    }

    Job *current = first;
    while (current) {
        if (current->status == JobStatus::PENDING) {
            return current;
        }
        current = current->next;
    }

    return nullptr;
}

void vkJob::WorkQueue::clear() {
    if (length == 0) {
        return;
    }

    Job *current = first;
    while (current) {
        Job *previous = current;
        current = current->next;
        delete previous;
    }

    length = 0;
    first = nullptr;
    last = nullptr;
}

bool vkJob::WorkQueue::done() {
    if (length == 0) {
        return true;
    }

    Job *current = first;
    while (current) {
        if (current->status != JobStatus::COMPLETE) {
            return false;
        }
        current = current->next;
    }

    return true;
}
