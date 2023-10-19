#include "scene.h"

Scene::Scene(int width, int height) : width(width), height(height) {}

void Scene::initSimpleScene() {
    initSimpleSpheresData();
    initSimpleSceneData();
}

void Scene::initSimpleSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(-2.0f, 2.0f, 1.0f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 20.0f;
    float theta = Deg2Rad(vFov);
    float h = tanf(theta / 2.0f);

    // Distance from camera lookfrom point to plane of perfect focus
    float focusDistance = 3.4f;
    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    auto w = glm::normalize(sceneData.camPosition - lookAt);
    auto u = glm::normalize(glm::cross(viewUp, w));
    auto v = glm::cross(w, u);

    startTime = glfwGetTime();
    sceneData.time = startTime;
    sceneData.spp = 4;
    sceneData.maxRayBounces = 3;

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

    sceneData.sphereCount = spheres.size();
}

void Scene::initSimpleSpheresData() {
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
    sphere3.genericProperty = glm::vec4(1.5f);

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
}

void Scene::initRayTracingInOneWeekendLastScene() {
#include <cstdlib> // brilliant

    // init spheres
    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            float choose_mat = (float)rand() / RAND_MAX;
            auto center = glm::vec3(float(a + 0.9f * rand() / RAND_MAX), 0.2f,
                                    float(b + 0.9f * rand() / RAND_MAX));
            auto albedo =
                glm::vec3((float)rand() / RAND_MAX, (float)rand() / RAND_MAX,
                          (float)rand() / RAND_MAX);

            if ((center - glm::vec3(4.0f, 0.2f, 0.0f)).length() > 0.9f) {
                if (choose_mat < 0.8) {
                    // diffuse
                    Sphere sphere = {};
                    sphere.center = center;
                    sphere.radius = 0.2f;
                    sphere.albedo = albedo;
                    sphere.materialType =
                        static_cast<std::underlying_type_t<MaterialType>>(
                            MaterialType::DIFFUSE);
                    sphere.genericProperty = glm::vec4(0.0f);
                    spheres.push_back(sphere);
                } else if (choose_mat < 0.95) {
                    // metal
                    Sphere sphere = {};
                    sphere.center = center;
                    sphere.radius = 0.2f;
                    sphere.albedo = albedo;
                    sphere.materialType =
                        static_cast<std::underlying_type_t<MaterialType>>(
                            MaterialType::METAL);
                    float fuzz = (float)rand() / RAND_MAX;
                    sphere.genericProperty = glm::vec4(fuzz);
                    spheres.push_back(sphere);
                } else {
                    // glass
                    Sphere sphere = {};
                    sphere.center = center;
                    sphere.radius = 0.2f;
                    sphere.albedo = glm::vec3(1.0f);
                    sphere.materialType =
                        static_cast<std::underlying_type_t<MaterialType>>(
                            MaterialType::DIELECTRIC);
                    sphere.genericProperty = glm::vec4(1.5f);
                    spheres.push_back(sphere);
                }
            }
        }
    }

    Sphere groundSphere = {};
    groundSphere.center = glm::vec3(0, -1000, 0);
    groundSphere.radius = 1000.0f;
    groundSphere.albedo = glm::vec3(0.5f);
    groundSphere.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(
            MaterialType::DIFFUSE);
    groundSphere.genericProperty = glm::vec4(0.0f);
    spheres.push_back(groundSphere);

    Sphere sphereDielectric = {};
    sphereDielectric.center = glm::vec3(0.0f, 1.0f, 0.0f);
    sphereDielectric.radius = 1.0f;
    sphereDielectric.albedo = glm::vec3(1.0f);
    sphereDielectric.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(
            MaterialType::DIELECTRIC);
    sphereDielectric.genericProperty = glm::vec4(1.5f);
    spheres.push_back(sphereDielectric);

    Sphere sphereDiffuse = {};
    sphereDiffuse.center = glm::vec3(-4.0f, 1.0f, 0.0f);
    sphereDiffuse.radius = 1.0f;
    sphereDiffuse.albedo = glm::vec3(0.4f, 0.2f, 0.1f);
    sphereDiffuse.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(
            MaterialType::DIFFUSE);
    sphereDiffuse.genericProperty = glm::vec4(0.0f);
    spheres.push_back(sphereDiffuse);

    Sphere sphereMetal = {};
    sphereMetal.center = glm::vec3(4.0f, 1.0f, 0.0f);
    sphereMetal.radius = 1.0f;
    sphereMetal.albedo = glm::vec3(0.7f, 0.6f, 0.5f);
    sphereMetal.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(MaterialType::METAL);
    sphereMetal.genericProperty = glm::vec4(0.0f);
    spheres.push_back(sphereMetal);

    // init scene data, another brillant code duplication
    sceneData = {};
    sceneData.camPosition = glm::vec3(13, 2, 3);
    auto lookAt = glm::vec3(0.0f, 0.0f, 0.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 20.0f;
    float theta = Deg2Rad(vFov);
    float h = tanf(theta / 2.0f);

    // Distance from camera lookfrom point to plane of perfect focus
    float focusDistance = 10.0f;
    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    auto w = glm::normalize(sceneData.camPosition - lookAt);
    auto u = glm::normalize(glm::cross(viewUp, w));
    auto v = glm::cross(w, u);

    startTime = glfwGetTime();
    sceneData.time = startTime;
    sceneData.spp = 1;
    sceneData.maxRayBounces = 3;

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

    sceneData.defocusAngle = 0.6f;
    auto defocusRadius =
        focusDistance * tanf(Deg2Rad(sceneData.defocusAngle / 2.0f));
    sceneData.camDefocusDiskHorizontal = u * defocusRadius;
    sceneData.camDefocusDiskVertical = v * defocusRadius;

    sceneData.sphereCount = spheres.size();
}
