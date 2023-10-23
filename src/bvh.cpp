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

// hmm... what should be the default amount of primitive count at each leaf
BVH::BVH() : BVH(4, PartitionStrategy::EqualCounts) {}

BVH::BVH(const int maxPrimitivesInLeafNode, PartitionStrategy partitionStrategy)
    : maxPrimitivesInLeafNode(std::min(255, maxPrimitivesInLeafNode)),
      partitionStrategy(partitionStrategy) {}

void BVH::build(const std::vector<Triangle> &triangles) {
    // initialize bvhTriangles for triangles
    auto triangleCount = triangles.size();
    std::vector<BVHPrimitive> bvhTriangles(triangleCount);
    for (size_t i = 0; i < triangleCount; i++) {
        bvhTriangles[i] = BVHPrimitive(i, triangles[i].getBoundingBox());
    }

    // build BVH for triangles using bvhTriangles
    auto totalNodes = 0;
    std::vector<uint32_t> orderedTriangleIndices;
    orderedTriangleIndices.reserve(triangleCount);
    auto root = buildHierarchy(bvhTriangles, 0, triangleCount, totalNodes,
                               orderedTriangleIndices);
    triangleIndices.swap(orderedTriangleIndices);
    bvhTriangles.clear();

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

    auto numberOfPrimitives = end - start;
    if (bBox.surfaceArea() <= 1e-4f ||
        numberOfPrimitives <= maxPrimitivesInLeafNode) {
        // recursion bottomed out: create leaf node
        auto firstTriangleOffset = orderedPrimitiveIndices.size();
        for (int i = start; i < end; i++) {
            int primitiveIdx = bvhPrimitives[i].primitiveIdx;
            orderedPrimitiveIndices.push_back(primitiveIdx);
        }
        node->initLeafNode(firstTriangleOffset, numberOfPrimitives, bBox);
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
            node->initLeafNode(firstTriangleOffset, numberOfPrimitives, bBox);
            return node;
        }

        // partition triangles into two sets and build children
        // TODO currently only implemented equal counts partition strategy
        auto splitAxis = centroidBBox.largestAxis();
        auto mid = (start + end) / 2;
        auto startIterator = std::next(bvhPrimitives.begin(), start);
        auto midIterator = std::next(bvhPrimitives.begin(), mid);
        auto endIterator = std::next(bvhPrimitives.begin(), end - 1) + 1;
        auto comparisionPredicate = [splitAxis](const BVHPrimitive &bvhPrim0,
                                                const BVHPrimitive &bvhPrim1) {
            return bvhPrim0.centroid[splitAxis] < bvhPrim1.centroid[splitAxis];
        };
        std::nth_element(startIterator, midIterator, endIterator,
                         comparisionPredicate);

        auto childOne = buildHierarchy(bvhPrimitives, start, mid, totalNodes,
                                       orderedPrimitiveIndices);
        auto childTwo = buildHierarchy(bvhPrimitives, mid, end, totalNodes,
                                       orderedPrimitiveIndices);
        node->initInnerNode(splitAxis, childOne, childTwo);
    }

    return node;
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
