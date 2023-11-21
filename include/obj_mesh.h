#pragma once

#include "config.h"
#include "triangle.h"
#include "bounding_box.h"
#include "mesh.h"

namespace vkMesh {

    class ObjMesh : public AbstractMesh {
    public:
        ObjMesh() = default;
        ObjMesh(const ObjMesh&) = default;

        std::vector<Triangle> triangles;
        std::vector<LinearBVHNode> linearBVHNodes; // bottom level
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
                        glm::vec3 &cornerX, glm::vec3& normalX,
                        glm::vec2& texCoordX);

        float getArea() const override;
        BoundingBox getBoundingBox() const override;
        std::vector<Triangle> getTriangleList() const override;
        bool isMeshUsable() const override;
        bool hasTexCoord() const override;

        private:
            /// counts initialized meshes
            static size_t meshCount;
    };

}
