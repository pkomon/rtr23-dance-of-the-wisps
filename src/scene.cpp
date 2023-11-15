#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"
#include <unordered_set>

Camera::Camera(SceneData &sceneData) : sceneData(&sceneData) {}

void Camera::update() {
    // TODO keep track of changes since last update and only do necessary
    // calculations

    float theta = glm::radians(verticalFov);
    float h = tanf(theta / 2.0f);

    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth = viewportHeight * (static_cast<float>(width) /
                                            static_cast<float>(height));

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
        viewportUpperLeft + 0.5f * (pixelDeltaU + pixelDeltaV);

    auto defocusRadius =
        focusDistance * tanf(glm::radians(defocusAngle / 2.0f));
    auto camDefocusDiskHorizontal = u * defocusRadius;
    auto camDefocusDiskVertical = v * defocusRadius;

    // update cpu-side of shader data (which will be used to update GPU-side on
    // next frame)
    sceneData->camPosition = position;
    sceneData->pixelDeltaU = pixelDeltaU;
    sceneData->pixelDeltaV = pixelDeltaV;
    sceneData->camPixel00Location = camPixel00Location;
    sceneData->defocusAngle = defocusAngle;
    sceneData->camDefocusDiskHorizontal = camDefocusDiskHorizontal;
    sceneData->camDefocusDiskVertical = camDefocusDiskVertical;
}

void Camera::translateLocal(const glm::vec3 &translation) {
    auto globalTranslation =
        translation.x * u + translation.y * v + translation.z * w;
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

void Scene::setCamera(const Camera &camera) {
    this->camera = camera;
    this->camera.sceneData = &this->sceneData;
}
Camera &Scene::getCamera() { return camera; }

void Scene::initSimpleObjMeshSceneData() {
    sceneData = {};
    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.spp = 32;
    sceneData.maxRayBounces = 3;
    sceneData.triangleCount = triangles.size();

    camera.width = width;
    camera.height = height;
    camera.position = {0.0f, 0.0f, -6.0f};
    camera.lookAt = {0.0f, 0.0f, -1.0f};
    camera.verticalFov = 90.0f;
    camera.defocusAngle = 5.0f;
    camera.focusDistance = 3.0f;
    camera.update();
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
    std::string teapotPath = modelsPathStr + "\\teapot.obj";

    // define materials
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.2f, 0.6f, 0.8f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::METAL, glm::vec3(0.8f, 0.6f, 0.2f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.5),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::EMITTER, glm::vec3(1.0f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.2f, 0.8f, 0.6f),
                           glm::vec4(0.0f));

    // load meshes
    auto mesh = std::make_shared<vkMesh::ObjMesh>();
    mesh->load(meshPath1);
    auto meshIndex = addMesh(mesh);

    auto mesh2 = std::make_shared<vkMesh::ObjMesh>();
    mesh2->load(meshPath2);
    auto mesh2Index = addMesh(mesh2);

    auto mesh3 = std::make_shared<vkMesh::ObjMesh>();
    mesh3->load(meshPath3);
    auto mesh3Index = addMesh(mesh3);

    auto mesh4 = std::make_shared<vkMesh::ObjMesh>();
    mesh4->load(meshPath2);
    auto mesh4Index = addMesh(mesh4);

    auto mesh5 = std::make_shared<vkMesh::ObjMesh>();
    mesh5->load(teapotPath);
    auto mesh5Index = addMesh(mesh5);

    // create objects
    objects.emplace_back(
        meshIndex, 0,
        glm::translate(glm::mat4(1.0f), glm::vec3(-2.0f, -0.5f, -2.0f)));
    objects.emplace_back(
        mesh2Index, 1,
        glm::translate(glm::mat4(1.0f), glm::vec3(2.0f, -0.5f, -2.0f)));

    auto mesh3Transform = glm::mat4(1.0f);
    mesh3Transform =
        glm::translate(mesh3Transform, glm::vec3(0.0f, -2.0f, 0.0f));
    mesh3Transform = glm::scale(mesh3Transform, glm::vec3(5.0f));
    objects.emplace_back(mesh3Index, 2, mesh3Transform);

    // TODO transform for emitter currently broken?
    auto mesh4Transform = glm::mat4(1.0f);
    // mesh4Transform = glm::translate(mesh4Transform, glm::vec3(0.0f, 0.0f,
    // 0.0f)); mesh4Transform = glm::scale(mesh4Transform, glm::vec3(100.0f));
    objects.emplace_back(mesh4Index, 3, mesh4Transform);

    auto mesh5Transform = glm::mat4(1.0f);
    mesh5Transform =
        glm::translate(mesh5Transform, glm::vec3(-0.0f, -0.5f, -3.0f));
    mesh5Transform = glm::scale(mesh5Transform, glm::vec3(0.3f));
    objects.emplace_back(mesh5Index, 4, mesh5Transform);

    initScene();
}

void Scene::initCornellBoxSceneData() {
    sceneData = {};
    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.spp = 4;
    sceneData.maxRayBounces = 2;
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

    // create materials
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.5f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(1.0f, 0.0f, 0.0f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.0f, 1.0f, 0.0f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::EMITTER, glm::vec3(40.0f),
                           glm::vec4(0.0f));

    // load meshes
    auto cBoxBaseMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxBaseMesh->load(cBoxBasePath);
    auto cBoxBaseMeshIndex = addMesh(cBoxBaseMesh);

    auto cBoxRedMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxRedMesh->load(cBoxRedPath);
    auto cBoxRedMeshIndex = addMesh(cBoxRedMesh);

    auto cBoxGreenMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxGreenMesh->load(cBoxGreenPath);
    auto cBoxGreenMeshIndex = addMesh(cBoxGreenMesh);

    auto smallBox = std::make_shared<vkMesh::ObjMesh>();
    smallBox->load(smallBoxPath);
    auto smallBoxMeshIndex = addMesh(smallBox);

    auto largeBox = std::make_shared<vkMesh::ObjMesh>();
    largeBox->load(largeBoxPath);
    auto largeBoxMeshIndex = addMesh(largeBox);

    auto bunny = std::make_shared<vkMesh::ObjMesh>();
    bunny->load(bunnyPath);
    auto bunnyMeshIndex = addMesh(bunny);

    auto dragon = std::make_shared<vkMesh::ObjMesh>();
    dragon->load(dragonPath);
    auto dragonMeshIndex = addMesh(dragon);

    auto lightPanelMesh = std::make_shared<vkMesh::ObjMesh>();
    lightPanelMesh->load(lightPanelPath);
    auto emitterMeshIndex = addMesh(lightPanelMesh);

    auto bunnyTransform = glm::mat4(1.0f);
    // bunnyTransform = glm::translate(bunnyTransform, glm::vec3(-7.0f, 1.0f,
    // 0.0f)); bunnyTransform = glm::scale(bunnyTransform, glm::vec3(0.75f));

    // auto bunnyTransform2 = glm::mat4(1.0f);
    // bunnyTransform2 = glm::translate(bunnyTransform2, glm::vec3(3.0f, 1.0f,
    // 0.0f)); bunnyTransform2 = glm::scale(bunnyTransform2, glm::vec3(0.75f));

    // create graphics objects, can reuse materials and meshes arbitrarily
    objects.emplace_back(cBoxBaseMeshIndex, 0, glm::mat4(1.0f));
    objects.emplace_back(cBoxRedMeshIndex, 1, glm::mat4(1.0f));
    objects.emplace_back(cBoxGreenMeshIndex, 2, glm::mat4(1.0f));
    objects.emplace_back(smallBoxMeshIndex, 0, glm::mat4(1.0f));
    // objects.emplace_back(smallBoxMeshIndex, 0,
    // glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(20.0f, 1.0f, 0.0f)),
    // glm::vec3(0.5f))); objects.emplace_back(smallBoxMeshIndex, 0,
    // glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-20.0f, 1.0f,
    // 0.0f)), glm::vec3(0.1f)));
    objects.emplace_back(bunnyMeshIndex, 0, bunnyTransform);
    objects.emplace_back(largeBoxMeshIndex, 0, glm::mat4(1.0f));
    // objects.emplace_back(bunnyMeshIndex, 0, bunnyTransform2);
    // objects.emplace_back(emitterMeshIndex, 3, glm::translate(glm::mat4(1.0f),
    // glm::vec3(0.0f, -1.0f, 0.0f))); // NOTE @can: -1.0 for demonstration
    // purposes
    objects.emplace_back(emitterMeshIndex, 3, glm::mat4(1.0f));
    objects.emplace_back(dragonMeshIndex, 0, glm::mat4(1.0f));

    initScene();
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

void Scene::initScene() {
    // fill pointers in graphics objects
    // TODO ugly, better solution
    for (auto &object : objects) {
        object.mesh = meshes[object.meshId].get();
        object.material = &materials[object.materialId];
    }

    // beware the importance of sequence of events
    // further encapsulation requires cross references etc. (avoiding for now)
    size_t totalNodes = 0;

    std::vector<size_t> meshIdsInOrder;
    std::unordered_set<size_t> meshIdsUsed;
    for (const auto &object : objects) {
        meshIdsUsed.insert(object.meshId);
    }
    for (auto meshId : meshIdsUsed) {
        totalNodes += bottomLevelBVHs[meshId].linearBVHNodes.size();
    }
    bottomLevelBVH = std::vector<LinearBVHNode>(totalNodes);

    auto nodesConsumed = 0;
    auto triangleIndexConsumed = 0;

    // for mesh id, contains object index of object that first used the mesh
    std::unordered_map<size_t, size_t> meshIdToObjectId;
    std::unordered_set<size_t> objectIndicesMissed;
    for (size_t i = 0; i < objects.size(); i++) {
        auto &object = objects[i];
        auto &material = materials[object.materialId];

        bool meshAlreadyUsed = meshIdToObjectId.contains(object.meshId);

        if (!meshAlreadyUsed) {
            auto &bottomLevelBvh = bottomLevelBVHs[object.meshId];

            for (const auto &triangle :
                 meshes[object.meshId]->getTriangleList()) {
                triangles.push_back(triangle);
            }

            if (material.type == MaterialType::EMITTER) {
                EmitterData emitter;
                int firstTriangleIdx = triangleIndices.size();
                int endTriangleIdx =
                    firstTriangleIdx +
                    bottomLevelBVHs[object.meshId].primitiveIndices.size() - 1;
                emitter.properties =
                    glm::vec4(firstTriangleIdx, endTriangleIdx,
                              meshes[object.meshId]->getArea(), i);
                emitterData.push_back(emitter);
            }

            updateTriangleIndices(bottomLevelBvh.primitiveIndices, true);

            updateTopLevelLeafNodes(nodesConsumed, object.transform, i,
                                    material.type, material.genericProperty,
                                    material.albedo);

            updateBottomLevelBVHNodes(bottomLevelBvh.linearBVHNodes,
                                      nodesConsumed, triangleIndexConsumed,
                                      bottomLevelBvh.primitiveIndices.size());

            meshIdToObjectId[object.meshId] = i;
        } else {
            auto firstUsageObjectId = meshIdToObjectId[object.meshId];
            auto existingNodeStart =
                meshIdTotopLevelLeafNode[firstUsageObjectId].mainProperties.x;
            updateTopLevelLeafNodes(existingNodeStart, object.transform, i,
                                    material.type, material.genericProperty,
                                    material.albedo);
        }
    }

    // build top level BVH
    BVH bvh(1, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(objects);
    objMeshIndices.swap(bvh.primitiveIndices);
    topLevelBVH.swap(bvh.linearBVHNodes);
}

size_t Scene::addMesh(const std::shared_ptr<AbstractMesh> &mesh) {
    BVH bvh(2, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(mesh->getTriangleList());
    meshes.push_back(mesh);
    bottomLevelBVHs.push_back(bvh);
    return meshes.size() - 1;
}

size_t Scene::addMaterial(const Material &material) {
    materials.push_back(material);
    return materials.size() - 1;
}

BoundingBox GraphicsObject::getBoundingBox() const {
    return BoundingBox::Transform(transform, mesh->getBoundingBox());
}
