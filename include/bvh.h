#pragma once

#include "bounding_box.h"
#include "config.h"
#include "triangle.h"
#include <memory>

enum class PartitionStrategy { EqualCounts };

struct BVHPrimitive {
    BVHPrimitive();
    BVHPrimitive(size_t primitiveIdx, const BoundingBox &bBox);

    size_t primitiveIdx;
    BoundingBox bBox;
    glm::vec3 centroid;
};

struct BVHBuildNode {
    void initLeafNode(int firstPrimitiveOffset, int primitiveCount,
                      const BoundingBox &bBox);
    void initInnerNode(int splitAxis, std::shared_ptr<BVHBuildNode> firstChild,
                       std::shared_ptr<BVHBuildNode> secondChild);

    BoundingBox bBox;
    std::shared_ptr<BVHBuildNode> children[2];
    int splitAxis, firstPrimitiveOffset, primitiveCount;
};

class BVH {
public:
    BVH();
    BVH(const int maxPrimitivesInLeafNode, PartitionStrategy partitionStrategy);

    void build(const std::vector<Triangle> &triangles);

    std::vector<uint32_t> triangleIndices;
    std::vector<LinearBVHNode> linearBVHNodes;

private:
    uint32_t maxPrimitivesInLeafNode;
    PartitionStrategy partitionStrategy = PartitionStrategy::EqualCounts;

    std::shared_ptr<BVHBuildNode>
    buildHierarchy(std::vector<BVHPrimitive> &bvhPrimitives, int start, int end,
                   int &totalNodes,
                   std::vector<uint32_t> &orderedPrimitiveIndices);
    int flattenBVHTree(std::shared_ptr<BVHBuildNode> buildNode, int &offset);
};