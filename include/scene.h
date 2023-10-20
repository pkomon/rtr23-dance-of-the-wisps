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

    std::vector<Triangle> triangles;
    SceneData sceneData;

    int width, height;
    float startTime;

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
};
