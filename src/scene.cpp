#include "scene.h"

Scene::Scene(int width, int height) : width(width), height(height) {}

void Scene::initSimpleScene() {
    initSimpleTriangleData();
    initSimpleTriangleSceneData();
}

void Scene::initSimpleTriangleSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f, 0.0f, 1.0f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 60.0f;
    float theta = Deg2Rad(vFov);
    float h = tanf(theta / 2.0f);

    // Distance from camera lookfrom point to plane of perfect focus
    float focusDistance = glm::length(sceneData.camPosition - lookAt);
    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    auto w = glm::normalize(sceneData.camPosition - lookAt);
    auto u = glm::normalize(glm::cross(viewUp, w));
    auto v = glm::cross(w, u);

    startTime = glfwGetTime();
    sceneData.time = startTime;
    sceneData.spp = 1;
    sceneData.maxRayBounces = 1;

    auto viewportHorizontal = viewportWidth * u;
    auto viewportVertical = viewportHeight * -v;
    sceneData.pixelDeltaU = viewportHorizontal / static_cast<float>(width);
    sceneData.pixelDeltaV = viewportVertical / static_cast<float>(height);

    auto viewportUpperLeft = sceneData.camPosition - (focusDistance * w) -
                             (viewportHorizontal / 2.0f) -
                             (viewportVertical / 2.0f);
    sceneData.camPixel00Location =
        viewportUpperLeft +
        0.5f * (sceneData.pixelDeltaU + sceneData.pixelDeltaV);

    sceneData.defocusAngle = 0.0f;
    auto defocusRadius =
        focusDistance * tanf(Deg2Rad(sceneData.defocusAngle / 2.0f));
    sceneData.camDefocusDiskHorizontal = u * defocusRadius;
    sceneData.camDefocusDiskVertical = v * defocusRadius;

    sceneData.triangleData = triangles.size();
}

void Scene::initSimpleTriangleData() {
    Triangle triangle = {};
    triangle.cornerA = glm::vec3(-0.5f, 0.0f, 0.0f);
    triangle.cornerB = glm::vec3(0.5f, 0.0f, 0.0f);
    triangle.cornerC = glm::vec3(0.0f, 0.5f, 0.0f);
    triangle.albedo = glm::vec3(1.0f, 0.0f, 0.0f);
    triangle.materialType = static_cast<std::underlying_type_t<MaterialType>>(
        MaterialType::DIFFUSE);
    triangle.genericProperty = glm::vec4(0.0f);

    triangles.push_back(triangle);
}