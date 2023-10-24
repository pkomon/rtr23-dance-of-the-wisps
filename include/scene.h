#pragma once

#include "config.h"
#include "triangle.h"
#include "bvh.h"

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

    std::vector<Triangle> triangles;
    SceneData sceneData;

    int width, height;
    std::chrono::steady_clock::time_point startTime;

    // at the moment we have only one bvh which operates for all triangles
    // that a scene uses
    BVH bvh;

    void initSimpleScene();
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
    // void updateTriangleIndices(const std::vector<uint32_t> &newIndices,
    //                            const bool applyTransform = false);
};
