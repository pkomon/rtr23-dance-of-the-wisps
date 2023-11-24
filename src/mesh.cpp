//
// Created by Patrick on 08/11/2023.
//
#include "mesh.h"

Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<Normal> &normals, const std::vector<Uv> &uvs,
           const std::vector<Index> &indices) :
        vertices(vertices),
        normals(normals),
        uvs(uvs),
        indices(indices)
{
    calculateAll();
}

BoundingBox Mesh::getBoundingBox() const {
    return aabb;
}

float Mesh::getArea() const {
    return area;
}

void Mesh::calculateAll() {
    calculateArea();
    calculateAabb();
    calculateTriangleList();
}

void Mesh::calculateArea() {
    float totalArea = 0;
    for (size_t i = 0; i < indices.size(); i += 3) {
        totalArea += calculateTriangleArea(vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]]);
    }
    area = totalArea;
}

void Mesh::calculateAabb() {
    BoundingBox boundingBox;
    for (const auto &v: vertices) {
        boundingBox = BoundingBox::Merge(boundingBox, v);
    }
    this->aabb = boundingBox;
}

float Mesh::calculateTriangleArea(const Vertex& v1, const Vertex& v2, const Vertex& v3) {
    return 0.5f * glm::length(glm::cross(v1 - v2, v1 - v3));
}

void Mesh::calculateTriangleList() {
    triangleList.reserve(indices.size() / 3);
    for (size_t i = 0; i < indices.size(); i += 3) {
        triangleList.emplace_back(vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]],
                               normals[indices[i]], normals[indices[i + 1]], normals[indices[i + 2]]);
    }
}

std::vector<Triangle> Mesh::getTriangleList() const {
    return triangleList;
}

bool Mesh::isMeshUsable() const {
    return !vertices.empty() && !indices.empty() && !normals.empty();
}

bool Mesh::hasTexCoord() const {
    return !uvs.empty();
}