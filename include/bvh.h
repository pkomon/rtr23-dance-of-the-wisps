#pragma once

#include "bounding_box.h"
#include "config.h"
#include "triangle.h"
#include "obj_mesh.h"
#include <memory>

enum class PartitionStrategy { SurfaceAreaHeuristic, EqualCounts };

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

struct SAHSplitBucket {
    int count = 0;
    BoundingBox bBox;
};

class BVH {
public:
    // /**
    //  * @brief Construct a new BVH::BVH object with the default
    //  * maxPrimitivesInLeafNode value and SurfaceAreaHeuristic strategy.
    //  * Currently the default value of maxPrimitivesInLeafNode is set to 64.
    //  * For the moment this value seems to be ok if the scene has many triangles.
    //  * However, when we have top and bottom level BVH's, a smaller value should
    //  * perform better.
    //  * @note Might be interesting to hear what other people say for the default
    //  * value. There is definitely a room for improvement--would be interesting
    //  * to read literature and experiment with different scenes.
    //  */
    // BVH();
    BVH(const int maxPrimitivesInLeafNode, PartitionStrategy partitionStrategy);

    /**
     * @brief Builds BVH using ObjMeshes as primitive. It can be thought as
     * building the top level BVH.
     */
    void build(const std::vector<vkMesh::ObjMesh> &meshes);
    /**
     * @brief Builds BVH using triangles as primitive. It can be thought as
     * building the bottom level BVH.
     */
    void build(const std::vector<Triangle> &triangles);

    std::vector<uint32_t> primitiveIndices;
    std::vector<LinearBVHNode> linearBVHNodes;

private:
    uint32_t maxPrimitivesInLeafNode;
    PartitionStrategy partitionStrategy = PartitionStrategy::EqualCounts;

    void build(std::vector<BVHPrimitive> &bvhPrimitives);
    std::shared_ptr<BVHBuildNode>
    buildHierarchy(std::vector<BVHPrimitive> &bvhPrimitives, int start, int end,
                   int &totalNodes,
                   std::vector<uint32_t> &orderedPrimitiveIndices);
    void partitionEqualCounts(std::vector<BVHPrimitive> &bvhPrimitives,
                              const int splitAxis, const int start,
                              const int mid, const int end);
    bool partitionSurfaceAreaHeuristic(std::vector<BVHPrimitive> &bvhPrimitives,
                                       const int splitAxis, const int start,
                                       int &mid, const int end,
                                       const BoundingBox &bBox,
                                       const BoundingBox &centroidBBox);
    int flattenBVHTree(std::shared_ptr<BVHBuildNode> buildNode, int &offset);
    int computeBucketIndex(const int bucketCount,
                           const BoundingBox &centroidBBox,
                           const glm::vec3 &pointOffset, const int splitAxis);
};