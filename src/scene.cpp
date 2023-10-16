#include "scene.h"

Scene::Scene(int width, int height) : width(width), height(height) {
    size_t sphereCount = 1;

    spheres.reserve(sphereCount);

    Sphere sphere = {};
    sphere.center = glm::vec3(0.0f, 0.0f, -1.0f);
    sphere.radius = 0.5;
    sphere.color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);

    Sphere sphere2 = {};
    sphere2.center = glm::vec3(0.0f, -100.5f, -1.0f);
    sphere2.radius = 100;
    sphere2.color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);

    spheres.push_back(sphere);
    spheres.push_back(sphere2);

    // camera related
    float focalLength = 1.0f;
    float viewportHeight = 2.0f;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f);
    startTime = glfwGetTime();
    sceneData.time = startTime;
    sceneData.spp = 16;

    auto viewportHorizontal = glm::vec3(viewportWidth, 0.0f, 0.0f);
    auto viewportVertical = glm::vec3(0.0f, -viewportHeight, 0.0f);
    sceneData.pixelDeltaU = viewportHorizontal / static_cast<float>(width);
    sceneData.pixelDeltaV = viewportVertical / static_cast<float>(height);

    auto viewportUpperLeft =
        sceneData.camPosition - glm::vec3(0.0f, 0.0f, focalLength) -
        (viewportHorizontal / 2.0f) - (viewportVertical / 2.0f);
    sceneData.camPixel00Location =
        viewportUpperLeft +
        0.5f * (sceneData.pixelDeltaU + sceneData.pixelDeltaV);

    sceneData.sphereCount = spheres.size();
}