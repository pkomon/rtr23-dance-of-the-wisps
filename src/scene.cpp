#include "scene.h"
#include "obj_mesh.h"

Scene::Scene(int width, int height) : width(width), height(height) {}

void Scene::initSimpleScene() {
    initSimpleTriangleData();
    initSimpleTriangleSceneData();
}

void Scene::initSimpleObjMeshScene() {
    initSimpleObjMeshData();
    initSimpleObjMeshSceneData();
}

void Scene::initSimpleTriangleSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f, 0.0f, 1.0f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 60.0f;
    float theta = glm::radians(vFov);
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
        focusDistance * tanf(glm::radians(sceneData.defocusAngle / 2.0f));
    sceneData.camDefocusDiskHorizontal = u * defocusRadius;
    sceneData.camDefocusDiskVertical = v * defocusRadius;

    sceneData.triangleCount = triangles.size();
}

void Scene::initSimpleTriangleData() {
    Triangle triangle = {};
    triangle.cornerA = glm::vec3(0.0f, 0.0f, 0.0f);
    triangle.cornerB = glm::vec3(-0.5f, 0.0f, 0.0f);
    triangle.cornerC = glm::vec3(-0.5f, 0.5f, 0.0f);
    triangle.albedo = glm::vec3(0.0f, 0.0f, 1.0f);
    triangle.materialType =
        static_cast<std::underlying_type_t<MaterialType>>(MaterialType::METAL);
    triangle.genericProperty = glm::vec4(1.0f);

    Triangle triangle2 = {};
    triangle2.cornerA = glm::vec3(0.0f, 0.0f, 0.0f);
    triangle2.cornerB = glm::vec3(0.0f, 0.5f, 0.0f);
    triangle2.cornerC = glm::vec3(-0.5f, 0.5f, 0.0f);
    triangle2.albedo = glm::vec3(0.0f, 0.0f, 1.0f);
    triangle2.materialType = static_cast<std::underlying_type_t<MaterialType>>(
        MaterialType::DIFFUSE);
    triangle2.genericProperty = glm::vec4(0.0f);

    triangles.push_back(triangle);
    triangles.push_back(triangle2);
}

void Scene::initSimpleObjMeshSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f, 0.0f, 1.0f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 90.0f;
    float theta = glm::radians(vFov);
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
    sceneData.spp = 16;
    sceneData.maxRayBounces = 2;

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
        focusDistance * tanf(glm::radians(sceneData.defocusAngle / 2.0f));
    sceneData.camDefocusDiskHorizontal = u * defocusRadius;
    sceneData.camDefocusDiskVertical = v * defocusRadius;

    sceneData.triangleCount = triangles.size();
}

void Scene::initSimpleObjMeshData() {
    // NOTE: this is ugly, but ok for now
    auto currentPath = std::filesystem::current_path(); // this should be root
    std::string modelsPathStr{currentPath.string() + std::string("\\models")};
    if (!std::filesystem::is_directory(
            std::filesystem::status(modelsPathStr))) {
        std::string msg = "Please run the application from the project root,";
        msg += " or modify access to the shaders directory manually.";
        msg += " See also Engine::make_pipeline().";
        throw std::runtime_error(msg);
    }

    std::string meshPath1 = modelsPathStr + "\\simpleTriangle.obj";
    std::string meshPath2 = modelsPathStr + "\\simplePlane.obj";
    std::string meshPath3 = modelsPathStr + "\\ground.obj";

    std::vector<vkMesh::ObjMesh> meshes = {};

    auto albedo = glm::vec3(0.2f, 0.6f, 0.8f);
    auto genericProperty = glm::vec4(0.0f);
    glm::mat4 modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(-2.0f, -0.5f, -2.0f));
    vkMesh::ObjMesh mesh(MaterialType::DIFFUSE, albedo, genericProperty);
    mesh.load(meshPath1, modelMat);
    meshes.push_back(mesh);

    albedo = glm::vec3(0.8f, 0.6f, 0.2f);
    genericProperty = glm::vec4(0.1f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(2.0f, -0.5f, -2.0f));
    vkMesh::ObjMesh mesh2(MaterialType::METAL, albedo, genericProperty);
    mesh2.load(meshPath2, modelMat);
    meshes.push_back(mesh2);

    albedo = glm::vec3(0.5f);
    genericProperty = glm::vec4(0.0f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, -2.0f, 0.0f));
    modelMat = glm::scale(modelMat, glm::vec3(5.0f));
    vkMesh::ObjMesh mesh3(MaterialType::DIFFUSE, albedo, genericProperty);
    mesh3.load(meshPath3, modelMat);
    meshes.push_back(mesh3);

    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, 0.0f, 10.0f));
    modelMat = glm::scale(modelMat, glm::vec3(100.0f));
    vkMesh::ObjMesh mesh4(MaterialType::EMITTER, glm::vec3(1.0f),
                          genericProperty);
    mesh4.load(meshPath2, modelMat);
    meshes.push_back(mesh4);

    for (const auto &mesh : meshes) {
        for (const auto &triangle : mesh.triangles) {
            triangles.push_back(triangle);
        }
    }
}
