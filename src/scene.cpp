#include "scene.h"

Scene::Scene(int width, int height) : width(width), height(height) {
    Sphere sphere = {};
    sphere.center = glm::vec3(0.0f, -100.5f, -1.0f);
    sphere.radius = 100.0f;
    sphere.albedo = glm::vec3(0.8f, 0.8f, 0.0f);
    sphere.materialType = static_cast<std::underlying_type_t<MaterialType>>(
        MaterialType::DIFFUSE);
    sphere.genericProperty = glm::vec4(0.0f);

    Sphere sphere2 = {};
    sphere2.center = glm::vec3(0.0f, 0.0f, -1.0f);
    sphere2.radius = 0.5f;
    sphere2.albedo = glm::vec3(0.1f, 0.2f, 0.5f);
    sphere2.materialType = static_cast<std::underlying_type_t<MaterialType>>(
        MaterialType::DIFFUSE);
    sphere2.genericProperty = glm::vec4(0.0f);

    Sphere sphere3 = {};
    sphere3.center = glm::vec3(-1.0f, 0.0f, -1.0f);
    sphere3.radius = 0.5f;
    sphere3.albedo = glm::vec3(0.8f, 0.8f, 0.8f);
    sphere3.materialType = static_cast<std::underlying_type_t<MaterialType>>(
        MaterialType::DIELECTRIC);
    sphere3.genericProperty = glm::vec4(1.45f);

    Sphere sphere4 = {};
    sphere4.center = glm::vec3(1.0f, 0.0f, -1.0f);
    sphere4.radius = 0.5f;
    sphere4.albedo = glm::vec3(0.8f, 0.6f, 0.2f);
    sphere4.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(MaterialType::METAL);
    sphere4.genericProperty = glm::vec4(0.0f);

    spheres.push_back(sphere);
    spheres.push_back(sphere2);
    spheres.push_back(sphere3);
    spheres.push_back(sphere4);

    // camera related
    float focalLength = 1.0f;
    float viewportHeight = 2.0f;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f);
    startTime = glfwGetTime();
    sceneData.time = startTime;
    sceneData.spp = 4;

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