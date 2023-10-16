#pragma once

#include "config.h"
#include "sphere.h"

struct SceneData {
    // TODO: improve the alignment
    alignas(16) glm::vec3 camPixel00Location;
    alignas(16) glm::vec3 pixelDeltaU;
    alignas(16) glm::vec3 pixelDeltaV;
    alignas(16) glm::vec3 camPosition;
    alignas(4) int sphereCount;
    alignas(4) float time;
    alignas(4) int spp;
};

class Scene {
public:
    Scene(int width, int height);

    std::vector<Sphere> spheres;
    SceneData sceneData;

    int width, height;
    float startTime;
};
