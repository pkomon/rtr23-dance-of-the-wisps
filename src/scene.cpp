#include "scene.h"

Scene::Scene(int width, int height) {
    size_t sphereCount = 1;

    spheres.reserve(sphereCount);

    Sphere sphere = {};
    sphere.center = glm::vec3(0.0, 0.0, -1.0);
    sphere.radius =  0.5;
    sphere.color = glm::vec4(1.0, 0.0, 0.0, 1.0);
    
    spheres.push_back(sphere);

    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f);
    sceneData.camForwards = glm::vec3(1.0f, 0.0f, 0.0f);
    sceneData.camRight = glm::vec3(0.0f, -1.0f, 0.0f);
    sceneData.camUp = glm::vec3(0.0f, 0.0f, 1.0f);
}