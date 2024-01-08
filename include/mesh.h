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
    virtual bool isMeshUsable() const = 0;
    virtual bool hasTexCoord() const = 0;
};

class Mesh : public AbstractMesh {
public:
    using Vertex = glm::vec3;
    using Normal = glm::vec3;
    using TexCoord = glm::vec2;
    using Index = std::size_t;

    Mesh() = default; // when using default constructor, need to explicitly call calculate* methods
    Mesh(const Mesh&) = default;

    Mesh(const std::vector<Vertex> &vertices, const std::vector<Normal> &normals, const std::vector<TexCoord> &uvs,
         const std::vector<Index> &indices);

    BoundingBox getBoundingBox() const override;
    float getArea() const override;
    std::vector<Triangle> getTriangleList() const override;
    bool isMeshUsable() const override;
    bool hasTexCoord() const override;

    void calculateAll();
    void calculateAabb();
    void calculateArea();

private:
    std::vector<Vertex> vertices;
    std::vector<Normal> normals;
    std::vector<TexCoord> texCoords;
    std::vector<Index> indices;

    BoundingBox aabb;
    float area = 0.0f;
    std::vector<Triangle> triangleList;

    void calculateTriangleList();

    static float calculateTriangleArea(const Vertex& v1, const Vertex& v2, const Vertex& v3);
};