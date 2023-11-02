#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"

Camera::Camera(SceneData& sceneData): sceneData(&sceneData) {}

void Camera::update() {
    // TODO keep track of changes since last update and only do necessary calculations

    float theta = glm::radians(verticalFov);
    float h = tanf(theta / 2.0f);

    // Distance from camera lookfrom point to plane of perfect focus
    float focusDistance = glm::length(position - lookAt);
    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth = viewportHeight * (static_cast<float>(width) / static_cast<float>(height));

    w = glm::normalize(position - lookAt);
    u = glm::normalize(glm::cross(viewUp, w));
    v = glm::cross(w, u);

    auto viewportHorizontal = viewportWidth * u;
    auto viewportVertical = viewportHeight * -v;

    auto pixelDeltaU = viewportHorizontal / static_cast<float>(width);
    auto pixelDeltaV = viewportVertical / static_cast<float>(height);

    auto viewportUpperLeft = position - (focusDistance * w) -
                             (viewportHorizontal / 2.0f) -
                             (viewportVertical / 2.0f);
    auto camPixel00Location =
            viewportUpperLeft +
            0.5f * (pixelDeltaU + pixelDeltaV);

    auto defocusRadius = focusDistance * tanf(glm::radians(defocusAngle / 2.0f));
    auto camDefocusDiskHorizontal = u * defocusRadius;
    auto camDefocusDiskVertical = v * defocusRadius;

    // update cpu-side of shader data (which will be used to update GPU-side on next frame)
    sceneData->camPosition = position;
    sceneData->pixelDeltaU = pixelDeltaU;
    sceneData->pixelDeltaV = pixelDeltaV;
    sceneData->camPixel00Location = camPixel00Location;
    sceneData->defocusAngle = defocusAngle;
    sceneData->camDefocusDiskHorizontal = camDefocusDiskHorizontal;
    sceneData->camDefocusDiskVertical = camDefocusDiskVertical;
}

void Camera::translateLocal(const glm::vec3 &translation) {
    auto globalTranslation = translation.x * u + translation.y * v + translation.z * w;
    this->position += globalTranslation;
    this->lookAt += globalTranslation;

}

Scene::Scene(int width, int height) : width(width), height(height) {}

void Scene::initSimpleObjMeshScene() {
    auto startTime = std::chrono::high_resolution_clock::now();
    initSimpleObjMeshData();
    initSimpleObjMeshSceneData();
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Scene (including bottom and top level BVH) built in "
              << duration.count() << "s." << std::endl;
}

void Scene::initCornellBoxScene() {
    auto startTime = std::chrono::high_resolution_clock::now();
    initCornellBoxMeshData();
    initCornellBoxSceneData();
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Scene (including bottom and top level BVH) built in "
              << duration.count() << "s." << std::endl;
}

Camera& Scene::getCamera() { return camera; }

void Scene::initSimpleObjMeshSceneData() {
    sceneData = {};
    sceneData.camPosition = glm::vec3(0.0f, 0.0f, 1.0f);
    auto lookAt = glm::vec3(0.0f, 0.0f, -1.0f);
    auto viewUp = glm::vec3(0.0f, 1.0f, 0.0f);

    float vFov = 90.0f;
    float theta = glm::radians(vFov);
    float h = tanf(theta / 2.0f);

    // Distance from camera lookfrom point to plane of perfect focus
    float focusDistance =
        glm::length(sceneData.camPosition - glm::vec3(0, 0, -2.0f));
    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth =
        viewportHeight * (static_cast<double>(width) / height);

    auto w = glm::normalize(sceneData.camPosition - lookAt);
    auto u = glm::normalize(glm::cross(viewUp, w));
    auto v = glm::cross(w, u);

    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.spp = 32;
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

    sceneData.defocusAngle = 5.0f;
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
    std::string bunnyPath = modelsPathStr + "\\teapot.obj";

    std::vector<vkMesh::ObjMesh> meshes = {};

    auto albedo = glm::vec3(0.2f, 0.6f, 0.8f);
    auto genericProperty = glm::vec4(0.0f);
    glm::mat4 modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(-2.0f, -0.5f, -2.0f));
    vkMesh::ObjMesh mesh(MaterialType::DIFFUSE, albedo, genericProperty,
                         modelMat);
    mesh.load(meshPath1);
    updateTriangleIndices(mesh.triangleIndices);
    meshes.push_back(mesh);

    albedo = glm::vec3(0.8f, 0.6f, 0.2f);
    genericProperty = glm::vec4(0.0f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(2.0f, -0.5f, -2.0f));
    vkMesh::ObjMesh mesh2(MaterialType::METAL, albedo, genericProperty,
                          modelMat);
    mesh2.load(meshPath2);
    updateTriangleIndices(mesh2.triangleIndices, true);
    meshes.push_back(mesh2);

    albedo = glm::vec3(0.5f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, -2.0f, 0.0f));
    modelMat = glm::scale(modelMat, glm::vec3(5.0f));
    vkMesh::ObjMesh mesh3(MaterialType::DIFFUSE, albedo, genericProperty,
                          modelMat);
    mesh3.load(meshPath3);
    updateTriangleIndices(mesh3.triangleIndices, true);
    meshes.push_back(mesh3);

    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(0.0f, 0.0f, 10.0f));
    modelMat = glm::scale(modelMat, glm::vec3(100.0f));
    vkMesh::ObjMesh mesh4(MaterialType::EMITTER, glm::vec3(1.0f),
                          genericProperty, modelMat);
    mesh4.load(meshPath2);
    updateTriangleIndices(mesh4.triangleIndices, true);
    meshes.push_back(mesh4);

    albedo = glm::vec3(0.2f, 0.8f, 0.6f);
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(-0.0f, -0.5f, -3.0f));
    modelMat = glm::scale(modelMat, glm::vec3(0.3f));
    vkMesh::ObjMesh mesh5(MaterialType::DIFFUSE, albedo, genericProperty,
                          modelMat);
    mesh5.load(bunnyPath);
    updateTriangleIndices(mesh5.triangleIndices, true);
    meshes.push_back(mesh5);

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
        updateTopLevelLeafNodes(nodesConsumed, mesh.model, mesh.id,
                                mesh.materialType, mesh.genericProperty,
                                mesh.albedo);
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
    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.spp = 4;
    sceneData.maxRayBounces = 3;
    sceneData.triangleCount = triangles.size();

    camera.width = width;
    camera.height = height;
    camera.position = {0.0f, 0.0f, 100.0f};
    camera.lookAt = {0.0f, 0.0f, -1.0f};
    camera.verticalFov = 35.0f;
    camera.defocusAngle = 0.0f;
    camera.update();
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
    // std::string bunnyPath = cornellBoxDirPath + "\\bunny.obj";
    std::string bunnyPath = cornellBoxDirPath + "\\bunny_low_poly.obj";
    std::string dragonPath = cornellBoxDirPath + "\\dragon_low_poly.obj";

    std::vector<vkMesh::ObjMesh> meshes = {};

    auto albedo = glm::vec3(0.5f);
    auto genericProperty = glm::vec4(0.0f);
    glm::mat4 modelMat = glm::mat4(1.0f);

    vkMesh::ObjMesh cBoxBaseMesh(MaterialType::DIFFUSE, albedo, genericProperty,
                                 modelMat);
    cBoxBaseMesh.load(cBoxBasePath);
    updateTriangleIndices(cBoxBaseMesh.triangleIndices);
    meshes.push_back(cBoxBaseMesh);

    albedo = glm::vec3(1.0f, 0.0f, 0.0f);
    vkMesh::ObjMesh cBoxRedMesh(MaterialType::DIFFUSE, albedo, genericProperty,
                                modelMat);
    cBoxRedMesh.load(cBoxRedPath);
    updateTriangleIndices(cBoxRedMesh.triangleIndices, true);
    meshes.push_back(cBoxRedMesh);

    albedo = glm::vec3(0.0f, 1.0f, 0.0f);
    vkMesh::ObjMesh cBoxGreenMesh(MaterialType::DIFFUSE, albedo,
                                  genericProperty, modelMat);
    cBoxGreenMesh.load(cBoxGreenPath);
    updateTriangleIndices(cBoxGreenMesh.triangleIndices, true);
    meshes.push_back(cBoxGreenMesh);

    albedo = glm::vec3(0.5f);
    vkMesh::ObjMesh smallBox(MaterialType::DIFFUSE, albedo, genericProperty,
                             modelMat);
    smallBox.load(smallBoxPath);
    updateTriangleIndices(smallBox.triangleIndices, true);
    meshes.push_back(smallBox);

    vkMesh::ObjMesh largeBox(MaterialType::DIFFUSE, albedo, genericProperty,
                             modelMat);
    largeBox.load(largeBoxPath);
    updateTriangleIndices(largeBox.triangleIndices, true);
    meshes.push_back(largeBox);

    modelMat = glm::translate(modelMat, glm::vec3(-7.0f, 1.0f, 0.0f));
    modelMat = glm::scale(modelMat, glm::vec3(0.75f));
    vkMesh::ObjMesh bunny(MaterialType::DIFFUSE, albedo, genericProperty,
                          modelMat);
    bunny.load(bunnyPath);
    auto origBunnyBBox = bunny.bBox;
    bunny.bBox = BoundingBox::Transform(bunny.model, bunny.bBox);
    auto updatedBunnyIndices =
        updateTriangleIndices(bunny.triangleIndices, true);
    meshes.push_back(bunny);

    // model reuse
    modelMat = glm::mat4(1.0f);
    modelMat = glm::translate(modelMat, glm::vec3(3.0f, 1.0f, 0.0f));
    modelMat = glm::scale(modelMat, glm::vec3(0.75f));
    vkMesh::ObjMesh bunny2(MaterialType::DIFFUSE, albedo, genericProperty,
                           modelMat);
    bunny2.bBox = BoundingBox::Transform(bunny2.model, origBunnyBBox);
    meshes.push_back(bunny2);

    modelMat = glm::mat4(1.0f);
    vkMesh::ObjMesh dragon(MaterialType::DIFFUSE, albedo, genericProperty, modelMat);
    dragon.load(dragonPath);
    updateTriangleIndices(dragon.triangleIndices, true);
    meshes.push_back(dragon);

    modelMat = glm::mat4(1.0f);
    vkMesh::ObjMesh lightPanelMesh(MaterialType::EMITTER, glm::vec3(40.0f),
                                   genericProperty, modelMat);
    lightPanelMesh.load(lightPanelPath);
    EmitterData emitter;
    int firstTriangleIdx = triangleIndices.size();
    int endTriangleIdx =
        firstTriangleIdx + lightPanelMesh.triangleIndices.size() - 1;
    emitter.properties = glm::vec4(firstTriangleIdx, endTriangleIdx,
                                   lightPanelMesh.getArea(), 0);
    emitterData.push_back(emitter);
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

        updateTopLevelLeafNodes(nodesConsumed, mesh.model, mesh.id,
                                mesh.materialType, mesh.genericProperty,
                                mesh.albedo);
        updateBottomLevelBVHNodes(mesh.linearBVHNodes, nodesConsumed,
                                  triangleIndexConsumed,
                                  mesh.triangleIndices.size());
    }

    // we need to update top level leaf node' bottom level root index such that
    // the mesh that we want to reuse points to the correct bottom level BVH
    meshIdTotopLevelLeafNode[bunny2.id].mainProperties.x =
        meshIdTotopLevelLeafNode[bunny.id].mainProperties.x;

    // build top level BVH
    BVH bvh(4, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(meshes);
    objMeshIndices.swap(bvh.primitiveIndices);
    topLevelBVH.swap(bvh.linearBVHNodes);
}

std::vector<uint32_t>
Scene::updateTriangleIndices(const std::vector<uint32_t> &newIndices,
                             const bool applyTransform) {
    if (!applyTransform) {
        // just add all new indices
        triangleIndices.insert(std::end(triangleIndices),
                               std::begin(newIndices), std::end(newIndices));
        return newIndices;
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
    return indices;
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

void Scene::updateTopLevelLeafNodes(const int nodesConsumed,
                                    const glm::mat4 &model, const size_t meshId,
                                    const MaterialType materialType,
                                    const glm::vec4 &genericProperty,
                                    const glm::vec3 &albedo) {
    TopLevelLeafNode topLevelLeafNode;
    topLevelLeafNode.inverseModel = glm::inverse(model);
    topLevelLeafNode.mainProperties = glm::vec<4, int>(
        nodesConsumed,
        static_cast<std::underlying_type_t<MaterialType>>(materialType), 0, 0);
    topLevelLeafNode.genericProperty = genericProperty;
    topLevelLeafNode.albedo = glm::vec4(albedo.x, albedo.y, albedo.z, 0.0);
    meshIdTotopLevelLeafNode.insert(
        std::pair<size_t, TopLevelLeafNode>(meshId, topLevelLeafNode));
}
