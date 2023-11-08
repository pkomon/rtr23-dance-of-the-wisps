#pragma once

#include "bounding_box.h"
#include "config.h"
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

/**
 * a type satisfies BoundingBoxable if it has a method getBoundingBox() that returns a BoundingBox object
 * tbh I just wanted to try out C++20 concepts
 */
template <typename T>
concept BoundingBoxable = requires(T obj) {
    { obj.getBoundingBox() } -> std::convertible_to<BoundingBox>;
};


class BVH {
public:
    /**
     * @brief Construct a new BVH::BVH object with the given
     * maxPrimitivesInLeafNode value and SurfaceAreaHeuristic strategy.
     * Bottom level BVH uses 16 as default (hard coded) value. Top level BVH
     * uses 1 as default (hard coded) value. For the moment these values seems
     * to be ok.
     * @note Might be interesting to hear what other people say for the default
     * value. There is definitely room for improvement--would be interesting
     * to read literature and experiment with different scenes.
     */
    BVH(const int maxPrimitivesInLeafNode, PartitionStrategy partitionStrategy);

    /**
     * @brief Builds BVH using any type as primitive, from which a bounding box can be obtained.
     * Using type Triangle, can be thought of as building the bottom-level BVH.
     * Using type ObjMesh, can be thought of as building the top-level BVH.
     */
    template <BoundingBoxable T>
    void build(const std::vector<T> &objects) {
        // initialize bvhPrimitives for objects to insert
        auto meshCount = objects.size();
        std::vector<BVHPrimitive> bvhPrimitives(meshCount);
        for (size_t i = 0; i < meshCount; i++) {
            bvhPrimitives[i] = BVHPrimitive(i, objects[i].getBoundingBox());
        }
        build(bvhPrimitives);
    }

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