#pragma once

#include "config.h"
#include "triangle.h"

struct SceneData {
    glm::vec3 camPixel00Location;
    int triangleCount;
    glm::vec3 pixelDeltaU;
    float time;
    glm::vec3 pixelDeltaV;
    int spp;
    glm::vec3 camPosition;
    float defocusAngle;
    glm::vec3 camDefocusDiskVertical;
    int maxRayBounces;
    glm::vec3 camDefocusDiskHorizontal;
};

class Scene {
public:
    Scene(int width, int height);

    std::vector<LinearBVHNode> topLevelBVH;
    std::vector<uint32_t> objMeshIndices;
    std::vector<TopLevelLeafNode> topLevelLeafNodes;
    std::vector<Triangle> triangles;
    std::vector<LinearBVHNode> bottomLevelBVH;
    std::vector<uint32_t> triangleIndices;
    SceneData sceneData;

    int width, height;
    std::chrono::steady_clock::time_point startTime;

    void initSimpleObjMeshScene();
    void initCornellBoxScene();

private:
    void initSimpleTriangleSceneData();
    void initSimpleTriangleData();
    void initSimpleObjMeshSceneData();
    void initSimpleObjMeshData();
    void initCornellBoxSceneData();
    void initCornellBoxMeshData();

    /**
     * @brief Updates triangleIndices with the provided indices. Does not check
     * whether provided indices already contained in this.triangleIndices (i.e.
     * caller responsibility).
     *
     * @param newIndices new triangle indices of a mesh
     * @param applyTransform if true, applies offset to each new index by
     * accounting current amount of triangle indices
     */
    void updateTriangleIndices(const std::vector<uint32_t> &newIndices,
                               const bool applyTransform = false);
    /**
     * @brief During loading an ObjMesh a (bottom level) BVH is built (see
     * ObjMesh::load). Since we would like to pass every bvh (i.e.
     * ObjMesh::linearBVHNodes) in a single array (i.e. each
     * ObjMesh::linearBVHNodes is concatanated into one array), we need to
     * update the LinearBVHNode::childIndex of each interior and leaf node. Not
     * doing this would lead to ununique childIndex values. Hence this method
     * updates each interior and leaf node' childIndex value.
     *
     * @param nodes nodes to update (ObjMesh::linearBVHNodes)
     * @param nodesConsumed nodes that are already updated, beware that this is
     * a non-const reference.
     * @param triangleIndexConsumed triangle indices that are already accounted,
     * beware that this is a non-const reference.
     * @param trianglesSize amount of triangles that an ObjMesh has
     */
    void updateBottomLevelBVHNodes(std::vector<LinearBVHNode> &nodes,
                                   int &nodesConsumed,
                                   int &triangleIndexConsumed,
                                   const int trianglesSize);
    /**
     * @brief Updates Scene::topLevelLeafNodes. Beware that it depends on
     * the size of Scene::bottomLevelBVH.
     */
    void updateTopLevelLeafNodes();
    /**
     * @brief Concatanates nodes into Scene::linearBVHNodes.
     * @param nodes nodes (ObjMesh::linearBVHNodes) to concatanate
     * Scene::linearBVHNodes.
     */
    void
    concatanateBottomLevelBVHNodes(const std::vector<LinearBVHNode> &nodes);
};
