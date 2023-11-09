//
// Created by Patrick on 08/11/2023.
//
#include "mesh.h"

Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<Normal> &normals, const std::vector<Uv> &uvs,
           const std::vector<std::array<Index, 3>> &indices) :
        vertices(vertices),
        normals(normals),
        uvs(uvs),
        indices(indices)
{
    calculateAabbAndArea();
}

BoundingBox Mesh::getBoundingBox() const {
    return aabb;
}

float Mesh::getArea() const {
    return area;
}

void Mesh::calculateAabbAndArea() {
    calculateAabb();
    calculateArea();
}

void Mesh::calculateArea() {
    float totalArea = 0;
    for (const auto& face : indices) {
        totalArea += calculateTriangleArea(vertices[face[0]], vertices[face[1]], vertices[face[2]]);
    }
    area = totalArea;
}

void Mesh::calculateAabb() {
    BoundingBox b;
    for (const auto &v: vertices) {
        b.Merge(b, v);
    }
    this->aabb = b;
}

float Mesh::calculateTriangleArea(const Vertex& v1, const Vertex& v2, const Vertex& v3) {
    return 0.5f * glm::length(glm::cross(v1 - v2, v1 - v3));
}

std::vector<Triangle> Mesh::getTriangleList() const {
    std::vector<Triangle> triangles;
    triangles.reserve(triangles.size());
    for (const auto& face : indices) {
        triangles.emplace_back(vertices[face[0]], vertices[face[1]], vertices[face[2]],
                               normals[face[0]], normals[face[1]], normals[face[2]]);
    }
    return triangles;
}
