#include "bvh.h"

BVHPrimitive::BVHPrimitive() {}

BVHPrimitive::BVHPrimitive(size_t primitiveIdx, const BoundingBox &bBox)
    : primitiveIdx(primitiveIdx), bBox(bBox), centroid(bBox.centroid()) {}

void BVHBuildNode::initLeafNode(int firstPrimitiveOffset, int primitiveCount,
                                const BoundingBox &bBox) {
    this->firstPrimitiveOffset = firstPrimitiveOffset;
    this->primitiveCount = primitiveCount;
    this->bBox = bBox;
    children[0] = nullptr;
    children[1] = nullptr;
}

void BVHBuildNode::initInnerNode(int splitAxis,
                                 std::shared_ptr<BVHBuildNode> firstChild,
                                 std::shared_ptr<BVHBuildNode> secondChild) {
    children[0] = firstChild;
    children[1] = secondChild;
    bBox = BoundingBox::Merge(children[0]->bBox, children[1]->bBox);
    this->splitAxis = splitAxis;
    primitiveCount = 0;
}

BVH::BVH(const int maxPrimitivesInLeafNode, PartitionStrategy partitionStrategy)
    : maxPrimitivesInLeafNode(std::min(255, maxPrimitivesInLeafNode)),
      partitionStrategy(partitionStrategy) {}

void BVH::build(const std::vector<vkMesh::ObjMesh> &meshes) {
    // initialize bvhPrimitives for meshes
    auto meshCount = meshes.size();
    std::vector<BVHPrimitive> bvhPrimitives(meshCount);
    for (size_t i = 0; i < meshCount; i++) {
        bvhPrimitives[i] = BVHPrimitive(i, meshes[i].bBox);
    }

    build(bvhPrimitives);
}

void BVH::build(const std::vector<Triangle> &triangles) {
    // initialize bvhTriangles for triangles
    auto triangleCount = triangles.size();
    std::vector<BVHPrimitive> bvhPrimitives(triangleCount);
    for (size_t i = 0; i < triangleCount; i++) {
        bvhPrimitives[i] = BVHPrimitive(i, triangles[i].getBoundingBox());
    }

    build(bvhPrimitives);
}

void BVH::build(std::vector<BVHPrimitive>& bvhPrimitives) {
    const int primitiveCount = bvhPrimitives.size();

    // build BVH for primitives using bvhPrimitives
    auto totalNodes = 0;
    std::vector<uint32_t> orderedPrimitiveIndices;
    orderedPrimitiveIndices.reserve(primitiveCount);
    auto root = buildHierarchy(bvhPrimitives, 0, primitiveCount, totalNodes,
                               orderedPrimitiveIndices);
    primitiveIndices.swap(orderedPrimitiveIndices);
    bvhPrimitives.clear();

    // convert BVH into compact representation in nodes array
    linearBVHNodes.reserve(totalNodes);
    for (int i = 0; i < totalNodes; i++) {
        LinearBVHNode linearNode = {};
        linearBVHNodes.push_back(linearNode);
    }
    auto offset = 0;
    flattenBVHTree(root, offset);
}

std::shared_ptr<BVHBuildNode>
BVH::buildHierarchy(std::vector<BVHPrimitive> &bvhPrimitives, int start,
                    int end, int &totalNodes,
                    std::vector<uint32_t> &orderedPrimitiveIndices) {

    // initialize BVHBuildNode for primitive range
    auto node = std::make_shared<BVHBuildNode>();
    ++totalNodes;

    // compute bounding box of all primitives in BVHBuildNode
    BoundingBox bBox;
    for (int i = start; i < end; i++) {
        bBox = BoundingBox::Merge(bBox, bvhPrimitives[i].bBox);
    }

    auto primitiveCount = end - start;
    if (bBox.surfaceArea() <= 1e-4f || primitiveCount <= 1) {
        // recursion bottomed out: create leaf node
        auto firstTriangleOffset = orderedPrimitiveIndices.size();
        for (int i = start; i < end; i++) {
            int primitiveIdx = bvhPrimitives[i].primitiveIdx;
            orderedPrimitiveIndices.push_back(primitiveIdx);
        }
        node->initLeafNode(firstTriangleOffset, primitiveCount, bBox);
        return node;
    } else {
        // compute bounding box of primitive centroid and choose split axis
        BoundingBox centroidBBox;
        for (auto i = start; i < end; i++) {
            centroidBBox =
                BoundingBox::Merge(centroidBBox, bvhPrimitives[i].centroid);
        }

        if (!centroidBBox.hasVolume()) {
            // create leaf node
            auto firstTriangleOffset = orderedPrimitiveIndices.size();
            for (int i = start; i < end; i++) {
                int primitiveIdx = bvhPrimitives[i].primitiveIdx;
                orderedPrimitiveIndices.push_back(primitiveIdx);
            }
            node->initLeafNode(firstTriangleOffset, primitiveCount, bBox);
            return node;
        }

        // partition triangles into two sets and build children
        auto splitAxis = centroidBBox.largestAxis();
        auto mid = (start + end) / 2;
        if (partitionStrategy == PartitionStrategy::SurfaceAreaHeuristic) {

            if (primitiveCount <= 2) {
                partitionEqualCounts(bvhPrimitives, splitAxis, start, mid, end);
            } else {
                // try to partition using SAH, beware the passed references
                bool hasPartitioned = partitionSurfaceAreaHeuristic(
                    bvhPrimitives, splitAxis, start, mid, end, bBox,
                    centroidBBox);

                // if hasn't partitioned, then create a leaf node
                if (!hasPartitioned) {
                    // create leaf node
                    auto firstTriangleOffset = orderedPrimitiveIndices.size();
                    for (int i = start; i < end; i++) {
                        int primitiveIdx = bvhPrimitives[i].primitiveIdx;
                        orderedPrimitiveIndices.push_back(primitiveIdx);
                    }
                    node->initLeafNode(firstTriangleOffset, primitiveCount,
                                       bBox);
                    return node;
                }
            }

        } else if (partitionStrategy == PartitionStrategy::EqualCounts) {
            partitionEqualCounts(bvhPrimitives, splitAxis, start, mid, end);
        } else {
            partitionEqualCounts(bvhPrimitives, splitAxis, start, mid, end);
        }

        auto childOne = buildHierarchy(bvhPrimitives, start, mid, totalNodes,
                                       orderedPrimitiveIndices);
        auto childTwo = buildHierarchy(bvhPrimitives, mid, end, totalNodes,
                                       orderedPrimitiveIndices);
        node->initInnerNode(splitAxis, childOne, childTwo);
    }

    return node;
}

void BVH::partitionEqualCounts(std::vector<BVHPrimitive> &bvhPrimitives,
                               const int splitAxis, const int start,
                               const int mid, const int end) {
    auto comparisionPredicate = [splitAxis](const BVHPrimitive &bvhPrim0,
                                            const BVHPrimitive &bvhPrim1) {
        return bvhPrim0.centroid[splitAxis] < bvhPrim1.centroid[splitAxis];
    };
    std::nth_element(&bvhPrimitives[start], &bvhPrimitives[mid],
                     &bvhPrimitives[end - 1] + 1, comparisionPredicate);
}

bool BVH::partitionSurfaceAreaHeuristic(
    std::vector<BVHPrimitive> &bvhPrimitives, const int splitAxis,
    const int start, int &mid, const int end, const BoundingBox &bBox,
    const BoundingBox &centroidBBox) {
    const int primitiveCount = end - start;
    /**
     * @brief allocate SAHSplitBucket array
     * @param bucketCount as mentioned in PBRT,
     * increasing/decreasing this value when there are many/few
     * primitives might be an improvement. TODO: It might be
     * interesting to set this value dynamically.
     */
    constexpr int bucketCount = 12;
    SAHSplitBucket buckets[bucketCount];

    // initialize SAHSplitBucket for SAH partition buckets
    for (int i = start; i < end; i++) {
        auto bucketIdx = computeBucketIndex(
            bucketCount, centroidBBox, bvhPrimitives[i].centroid, splitAxis);
        buckets[bucketIdx].count++;
        buckets[bucketIdx].bBox =
            BoundingBox::Merge(buckets[bucketIdx].bBox, bvhPrimitives[i].bBox);
    }

    /**
     * @brief Compute costs for splitting after each bucket. Loop
     * over all buckets and initialize the estimated cost for
     * splitting after the ith bucket.
     * @param estimatedCosts no splitting is necessary after the
     * last bucket since elements need not to be split after the
     * last bucket
     * @param traversalCost arbitrarily set value
     */
    float estimatedCosts[bucketCount - 1];
    const float traversalCost = 1;
    for (int i = 0; i < bucketCount - 1; i++) {
        BoundingBox bBox0, bBox1;
        int count0 = 0, count1 = 0;

        for (int j = 0; j <= i; j++) {
            bBox0 = BoundingBox::Merge(bBox0, buckets[j].bBox);
            count0 += buckets[j].count;
        }
        for (int j = i + 1; j < bucketCount; j++) {
            bBox1 = BoundingBox::Merge(bBox1, buckets[j].bBox);
            count1 += buckets[j].count;
        }

        estimatedCosts[i] = traversalCost + (count0 * bBox0.surfaceArea() +
                                             count1 * bBox1.surfaceArea()) /
                                                bBox.surfaceArea();
    }

    // find bucket to split at that minimizes SAH metric
    int minCostIdx = 0;
    float minCost = estimatedCosts[0];
    for (int i = 1; i < bucketCount - 1; i++) {
        if (estimatedCosts[i] < minCost) {
            minCost = estimatedCosts[i];
            minCostIdx = i;
        }
    }

    // try to split triangles at selected SAH bucket, otherwise return false
    const float leafCost = primitiveCount * traversalCost;
    if (primitiveCount > maxPrimitivesInLeafNode || minCost < leafCost) {
        auto comparisonPredicate = [&](const BVHPrimitive &bvhPrim) {
            auto bucketIdx = computeBucketIndex(bucketCount, centroidBBox,
                                                bvhPrim.centroid, splitAxis);
            return bucketIdx <= minCostIdx;
        };
        auto pMid =
            std::partition(&bvhPrimitives[start], &bvhPrimitives[end - 1] + 1,
                           comparisonPredicate);
        mid = pMid - &bvhPrimitives[0];
        return true;
    }

    return false;
}

int BVH::flattenBVHTree(std::shared_ptr<BVHBuildNode> buildNode, int &offset) {
    auto &linearNode = linearBVHNodes[offset];
    linearNode.minCorner = buildNode->bBox.minCorner;
    linearNode.maxCorner = buildNode->bBox.maxCorner;
    int nodeOffset = offset++;

    if (buildNode->primitiveCount > 0) {
        // leaf
        linearNode.childIndex = buildNode->firstPrimitiveOffset;
        linearNode.primitiveCount = buildNode->primitiveCount;
    } else {
        // buildNode.primitiveCount is 0 (i.e. interior node).
        // linearNode.primitiveCount is used as node.splitAxis indicator.
        // Yet, we change the sign of it to not violate interiorNode logic.
        linearNode.primitiveCount = -buildNode->splitAxis;
        flattenBVHTree(buildNode->children[0], offset);
        linearNode.childIndex = flattenBVHTree(buildNode->children[1], offset);
    }
    return nodeOffset;
}

int BVH::computeBucketIndex(const int bucketCount,
                            const BoundingBox &centroidBoundingBox,
                            const glm::vec3 &pointOffset, const int splitAxis) {
    auto offset = centroidBoundingBox.offset(pointOffset)[splitAxis];
    auto result = bucketCount * offset;
    if (result < 0) {
        result = 0;
    }
    if (result >= bucketCount || isnan(result)) {
        result = bucketCount - 1;
    }
    return result;
}
