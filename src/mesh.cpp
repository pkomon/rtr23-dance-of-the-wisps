//
// Created by Patrick on 08/11/2023.
//
#include "mesh.h"

Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<Normal> &normals, const std::vector<TexCoord> &uvs,
           const std::vector<Index> &indices) :
        vertices(vertices),
        normals(normals),
        texCoords(uvs),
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
        Triangle tri = {vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]],
                        normals[indices[i]], normals[indices[i + 1]], normals[indices[i + 2]]};

        if (hasTexCoord()) {
            tri.texCoordA = texCoords[indices[i]];
            tri.texCoordB = texCoords[indices[i + 1]];
            tri.texCoordC = texCoords[indices[i + 2]];
        }

        triangleList.push_back(tri);
    }
}

std::vector<Triangle> Mesh::getTriangleList() const {
    return triangleList;
}

bool Mesh::isMeshUsable() const {
    return !vertices.empty() && !indices.empty() && !normals.empty();
}

bool Mesh::hasTexCoord() const {
    return !texCoords.empty();
}