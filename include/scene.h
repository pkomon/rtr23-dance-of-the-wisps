#pragma once

#include "config.h"
#include "sphere.h"

struct SceneData {
    alignas(16) glm::vec3 camPixel00Location;
    alignas(16) glm::vec3 pixelDeltaU;
    alignas(16) glm::vec3 pixelDeltaV;
    alignas(16) glm::vec3 camPosition;
    alignas(4) int sphereCount;
};

class Scene {
public:
    Scene(int width, int height);

    std::vector<Sphere> spheres;
    SceneData sceneData;

    int width, height;
};
