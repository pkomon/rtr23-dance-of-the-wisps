#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"

Scene::Scene(int width, int height) : width(width), height(height) {}

void Scene::initSimpleObjMeshScene() {
    auto startTime = std::chrono::high_resolution_clock::now();
    initSimpleObjMeshData();
    initSimpleObjMeshSceneData();
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Scene (including bottom and top level BVH) built in "
              << duration << "." << std::endl;
}

void Scene::initCornellBoxScene() {
    auto startTime = std::chrono::high_resolution_clock::now();
    initCornellBoxMeshData();
    initCornellBoxSceneData();
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Scene (including bottom and top level BVH) built in "
              << duration << "." << std::endl;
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

    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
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

    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.spp = 1;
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
    updateTriangleIndices(mesh.triangleIndices);
    meshes.push_back(mesh);

    albedo = glm::vec3(0.8f, 0.6f, 0.2f);
    genericProperty = glm::vec4(0.1f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(2.0f, -0.5f, -2.0f));
    vkMesh::ObjMesh mesh2(MaterialType::METAL, albedo, genericProperty);
    mesh2.load(meshPath2, modelMat);
    updateTriangleIndices(mesh2.triangleIndices, true);
    meshes.push_back(mesh2);

    albedo = glm::vec3(0.5f);
    genericProperty = glm::vec4(0.0f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, -2.0f, 0.0f));
    modelMat = glm::scale(modelMat, glm::vec3(5.0f));
    vkMesh::ObjMesh mesh3(MaterialType::DIFFUSE, albedo, genericProperty);
    mesh3.load(meshPath3, modelMat);
    updateTriangleIndices(mesh3.triangleIndices, true);
    meshes.push_back(mesh3);

    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, 0.0f, 10.0f));
    modelMat = glm::scale(modelMat, glm::vec3(100.0f));
    vkMesh::ObjMesh mesh4(MaterialType::EMITTER, glm::vec3(1.0f),
                          genericProperty);
    mesh4.load(meshPath2, modelMat);
    updateTriangleIndices(mesh4.triangleIndices, true);
    meshes.push_back(mesh4);

    // beware the importance of sequence of events
    // further encapsulation requires cross references etc. (avoiding for now)
    auto nodesConsumed = 0;
    auto triangleIndexConsumed = 0;
    for (auto &mesh : meshes) {
        for (const auto &triangle : mesh.triangles) {
            triangles.push_back(triangle);
        }
        updateTopLevelLeafNodes(nodesConsumed);
        updateBottomLevelBVHNodes(mesh.linearBVHNodes, nodesConsumed,
                                  triangleIndexConsumed,
                                  mesh.triangleIndices.size());
    }

    // build top level bvh
    BVH bvh(1, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(meshes);
    objMeshIndices.swap(bvh.primitiveIndices);
    topLevelBVH.swap(bvh.linearBVHNodes);
}

void Scene::initCornellBoxSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(-0.42621f, 0.217299f, 95.7483f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 35.0f;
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

    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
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

    sceneData.defocusAngle = 0.0f;
    auto defocusRadius =
        focusDistance * tanf(glm::radians(sceneData.defocusAngle / 2.0f));
    sceneData.camDefocusDiskHorizontal = u * defocusRadius;
    sceneData.camDefocusDiskVertical = v * defocusRadius;

    sceneData.triangleCount = triangles.size();
}

void Scene::initCornellBoxMeshData() {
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

    std::string cornellBoxDirPath = modelsPathStr + "\\cornell_box";
    std::string cBoxBasePath = cornellBoxDirPath + "\\cbox_base.obj";
    std::string cBoxRedPath = cornellBoxDirPath + "\\cbox_red.obj";
    std::string cBoxGreenPath = cornellBoxDirPath + "\\cbox_green.obj";
    std::string smallBoxPath = cornellBoxDirPath + "\\small_box.obj";
    std::string largeBoxPath = cornellBoxDirPath + "\\large_box.obj";
    std::string lightPanelPath = cornellBoxDirPath + "\\light.obj";
    std::string bunnyPath = cornellBoxDirPath + "\\bunny.obj";
    // std::string dragonPath = cornellBoxDirPath + "\\dragon.obj";

    std::vector<vkMesh::ObjMesh> meshes = {};

    auto albedo = glm::vec3(0.5f);
    auto genericProperty = glm::vec4(0.0f);
    glm::mat4 modelMat = glm::mat4(1.0f);

    vkMesh::ObjMesh cBoxBaseMesh(MaterialType::DIFFUSE, albedo,
                                 genericProperty);
    cBoxBaseMesh.load(cBoxBasePath, modelMat);
    updateTriangleIndices(cBoxBaseMesh.triangleIndices);
    meshes.push_back(cBoxBaseMesh);

    albedo = glm::vec3(1.0f, 0.0f, 0.0f);
    vkMesh::ObjMesh cBoxRedMesh(MaterialType::DIFFUSE, albedo, genericProperty);
    cBoxRedMesh.load(cBoxRedPath, modelMat);
    updateTriangleIndices(cBoxRedMesh.triangleIndices, true);
    meshes.push_back(cBoxRedMesh);

    albedo = glm::vec3(0.0f, 1.0f, 0.0f);
    vkMesh::ObjMesh cBoxGreenMesh(MaterialType::DIFFUSE, albedo,
                                  genericProperty);
    cBoxGreenMesh.load(cBoxGreenPath, modelMat);
    updateTriangleIndices(cBoxGreenMesh.triangleIndices, true);
    meshes.push_back(cBoxGreenMesh);

    albedo = glm::vec3(0.5f);
    vkMesh::ObjMesh smallBox(MaterialType::DIFFUSE, albedo, genericProperty);
    smallBox.load(smallBoxPath, modelMat);
    updateTriangleIndices(smallBox.triangleIndices, true);
    meshes.push_back(smallBox);

    vkMesh::ObjMesh largeBox(MaterialType::DIFFUSE, albedo, genericProperty);
    largeBox.load(largeBoxPath, modelMat);
    updateTriangleIndices(largeBox.triangleIndices, true);
    meshes.push_back(largeBox);

    vkMesh::ObjMesh bunny(MaterialType::DIFFUSE, albedo, genericProperty);
    bunny.load(bunnyPath, modelMat);
    updateTriangleIndices(bunny.triangleIndices, true);
    meshes.push_back(bunny);

    vkMesh::ObjMesh lightPanelMesh(MaterialType::EMITTER, glm::vec3(40.0f),
                                   genericProperty);
    lightPanelMesh.load(lightPanelPath, modelMat);
    updateTriangleIndices(lightPanelMesh.triangleIndices, true);
    meshes.push_back(lightPanelMesh);

    // beware the importance of sequence of events
    // further encapsulation requires cross references etc. (avoiding for now)
    auto totalNodes = 0;
    for (auto &mesh : meshes) {
        totalNodes += mesh.linearBVHNodes.size();
    }
    bottomLevelBVH = std::vector<LinearBVHNode>(totalNodes);

    auto nodesConsumed = 0;
    auto triangleIndexConsumed = 0;
    for (auto &mesh : meshes) {
        for (const auto &triangle : mesh.triangles) {
            triangles.push_back(triangle);
        }

        updateTopLevelLeafNodes(nodesConsumed);
        updateBottomLevelBVHNodes(mesh.linearBVHNodes, nodesConsumed,
                                  triangleIndexConsumed,
                                  mesh.triangleIndices.size());
    }

    // build top level BVH
    BVH bvh(1, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(meshes);
    objMeshIndices.swap(bvh.primitiveIndices);
    topLevelBVH.swap(bvh.linearBVHNodes);
}

void Scene::updateTriangleIndices(const std::vector<uint32_t> &newIndices,
                                  const bool applyTransform) {
    if (!applyTransform) {
        // just add all new indices
        triangleIndices.insert(std::end(triangleIndices),
                               std::begin(newIndices), std::end(newIndices));
        return;
    }

    // apply offset (this->triangleIndices.size()) to each new index
    auto offSetIndices = [&](uint32_t i) {
        return (uint32_t)triangleIndices.size() + i;
    };
    std::vector<uint32_t> indices(newIndices.size());
    std::transform(newIndices.begin(), newIndices.end(), indices.begin(),
                   offSetIndices);
    triangleIndices.insert(std::end(triangleIndices), std::begin(indices),
                           std::end(indices));
}

void Scene::updateBottomLevelBVHNodes(std::vector<LinearBVHNode> &nodes,
                                      int &nodesConsumed,
                                      int &triangleIndexConsumed,
                                      const int trianglesSize) {
    const auto nodesUsed = nodes.size();
    auto i = 0;
    for (LinearBVHNode &nodeToUpdate : nodes) {
        if (nodeToUpdate.primitiveCount > 0) {
            // leaf node: since child index refers to triangle index location we
            // need to apply an offset of triangleIndexConsumed
            nodeToUpdate.childIndex += triangleIndexConsumed;
        } else {
            // interior node: since childIndex refers to index into the
            // linearBVHNodes array, we need to apply an offset of nodesConsumed
            nodeToUpdate.childIndex += nodesConsumed;
        }

        // place updated node into the bottom level BVH
        bottomLevelBVH[nodesConsumed + i] = nodeToUpdate;
        ++i;
    }

    // lastly we need to update nodesConsumed and triangleIndexConsumed with the
    // used amount nodes and triangles
    nodesConsumed += nodesUsed;
    triangleIndexConsumed += trianglesSize;
}

void Scene::updateTopLevelLeafNodes(const int nodesConsumed) {
    TopLevelLeafNode topLevelLeafNode;
    topLevelLeafNode.bottomLevelRootIndex = nodesConsumed;
    topLevelLeafNodes.push_back(topLevelLeafNode);
}
