#pragma once

#include "config.h"
#include "sphere.h"

struct SceneData {
    glm::vec3 camPixel00Location;
    int sphereCount;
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

enum class MaterialType {
    DIFFUSE, METAL, DIELECTRIC
};

class Scene {
public:
    Scene(int width, int height);

    std::vector<Sphere> spheres;
    SceneData sceneData;

    int width, height;
    float startTime;

    void initSimpleScene();
    void initRayTracingInOneWeekendLastScene(); // great name
private:
    void initSimpleSceneData();
    void initSimpleSpheresData();
};
