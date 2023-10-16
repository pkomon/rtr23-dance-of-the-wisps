#pragma once

#include "config.h"
#include "sphere.h"

struct SceneData {
    alignas(16) glm::vec3 camForwards;
    alignas(16) glm::vec3 camRight;
    alignas(16) glm::vec3 camUp;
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
