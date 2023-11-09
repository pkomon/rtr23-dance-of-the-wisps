#pragma once

#include "config.h"
#include "triangle.h"
#include "bounding_box.h"
#include "bvh.h"

class AbstractMesh {
public:
    AbstractMesh() = default;
    AbstractMesh(const AbstractMesh&) = default;

    virtual BoundingBox getBoundingBox() const = 0;
    virtual float getArea() const = 0;
    virtual std::vector<Triangle> getTriangleList() const = 0;
};

class Mesh : public AbstractMesh {
public:
    using Vertex = glm::vec3;
    using Normal = glm::vec3;
    using Uv = glm::vec2;
    using Index = std::size_t;

    std::vector<Vertex> vertices;
    std::vector<Normal> normals;
    std::vector<Uv> uvs;
    std::vector<std::array<Index, 3>> indices;

    Mesh() = default; // when using default constructor, need to explicitly call calculate* methods
    Mesh(const Mesh&) = default;

    Mesh(const std::vector<Vertex> &vertices, const std::vector<Normal> &normals, const std::vector<Uv> &uvs,
         const std::vector<std::array<Index, 3>> &indices);

    BoundingBox getBoundingBox() const override;
    float getArea() const override;
    std::vector<Triangle> getTriangleList() const override;

    void calculateAabbAndArea();
    void calculateAabb();
    void calculateArea();

private:
    BoundingBox aabb;
    float area = 0.0f;
    std::vector<Triangle> triangleList;

    static float calculateTriangleArea(const Vertex& v1, const Vertex& v2, const Vertex& v3);
};

//TODO remove, unused?
/*
namespace vkMesh {

    vk::VertexInputBindingDescription getVertexInputBindingDescription() {
        vk::VertexInputBindingDescription bindingDesc;
        bindingDesc.binding = 0;
        bindingDesc.stride = 11 * sizeof(float); // x y z r g b u v nx ny nz
        bindingDesc.inputRate = vk::VertexInputRate::eVertex;

        return bindingDesc;
    }

    std::vector<vk::VertexInputAttributeDescription>
    getVertexInputAttributeDescription() {
        std::vector<vk::VertexInputAttributeDescription> attributes;

        
        vk::VertexInputAttributeDescription dummyDesc;
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);
        attributes.push_back(dummyDesc);

        // Position
        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = vk::Format::eR32G32B32Sfloat;
        attributes[0].offset = 0;

        // Color
        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = vk::Format::eR32G32B32Sfloat;
        // remember: first three floats are for position
        attributes[1].offset = 3 * sizeof(float);

        // TextureCoord
        attributes[2].binding = 0;
        attributes[2].location = 2;
        attributes[2].format = vk::Format::eR32G32Sfloat;
        attributes[2].offset = 6 * sizeof(float);

        // Normals
        attributes[3].binding = 0;
        attributes[3].location = 3;
        attributes[3].format = vk::Format::eR32G32B32Sfloat;
        attributes[3].offset = 8 * sizeof(float);

        return attributes;
    }
}
*/