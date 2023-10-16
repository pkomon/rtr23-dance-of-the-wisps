#include "scene.h"

Scene::Scene(int width, int height) {
    size_t sphereCount = 1;

    spheres.reserve(sphereCount);

    Sphere sphere = {
        glm::vec3(3.0, 0.0, 0.0), 1.0, glm::vec4(0.0, 0.0, 1.0, 1.0)
    };
    spheres.push_back(sphere);

    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f);
    sceneData.camForwards = glm::vec3(1.0f, 0.0f, 0.0f);
    sceneData.camRight = glm::vec3(0.0f, -1.0f, 0.0f);
    sceneData.camUp = glm::vec3(0.0f, 0.0f, 1.0f);
}