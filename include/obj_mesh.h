#pragma once

#include "config.h"
#include "triangle.h"
#include "bounding_box.h"

namespace vkMesh {

    class ObjMesh {
    public:
        ObjMesh(const MaterialType &materialType, const glm::vec3 &albedo,
                const glm::vec4 &genericProperty, const glm::mat4 model);
        
        const size_t id;

        std::vector<float> vertices;
        std::vector<uint32_t> triangleIndices;
        std::vector<Triangle> triangles;
        std::vector<LinearBVHNode> linearBVHNodes; // bottom level

        std::unordered_map<std::string, uint32_t> history;
        std::unordered_map<std::string, glm::vec3> colors; //TODO remove, unused?
        glm::vec3 albedo;
        MaterialType materialType;
        glm::vec4 genericProperty;
        BoundingBox bBox;

        std::vector<glm::vec3> v, vn;
        std::vector<glm::vec2> vt;
        glm::mat4 model;

        void load(const std::string &fileName);
        void readVertexData(const std::vector<std::string> &words);
        void readTexcoordData(const std::vector<std::string> &words);
        void readNormalData(const std::vector<std::string> &words);
        void readFaceData(const std::vector<std::string> &words);
        void readCorner(const std::string &vertexDescription,
                        glm::vec3 &cornerX, glm::vec3& normalX);
        float getArea();

        const BoundingBox& getBoundingBox() const;

        private:
            /// counts initialized meshes
            static size_t meshCount;
    };

}
