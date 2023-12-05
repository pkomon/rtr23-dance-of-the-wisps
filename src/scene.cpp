#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"
#include <sstream>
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

Scene::Scene(int width, int height) : width(width), height(height) {
    meshIdToImagePath.reserve(MAX_TEXTURES);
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

void Scene::initCornellBoxSceneData() {
    sceneData = {};
    startTime = std::chrono::high_resolution_clock::now();
    sceneData.time = 0.0f;
    sceneData.sqrtSpp = 2;
    sceneData.maxRayBounces = 2;
    sceneData.triangleCount = triangles.size();
    sceneData.filterType =
        static_cast<std::underlying_type_t<FilterType>>(FilterType::GAUSSIAN);

    camera.width = width;
    camera.height = height;
    camera.position = {0.0f, 0.0f, 100.0f};
    camera.lookAt = {0.0f, 0.0f, -1.0f};
    camera.verticalFov = 35.0f;
    camera.defocusAngle = 0.5f;
    camera.update();
}

void Scene::initCornellBoxMeshData() {
    // current path should be project root
    const auto currentPath =
        std::filesystem::current_path(); // this should be root
    const std::string modelsPathStr{currentPath.string() +
                                    std::string("\\models")};
    checkDirectoryExist(modelsPathStr);

    const std::string texturesPathStr{currentPath.string() +
                                      std::string("\\textures")};
    checkDirectoryExist(texturesPathStr);

    // ObjMesh paths
    std::vector<std::string> filePaths;
    std::string cornellBoxDirPath = modelsPathStr + "\\cornell_box";
    checkDirectoryExist(cornellBoxDirPath);
    std::string cBoxBasePath = cornellBoxDirPath + "\\cbox_base.obj";
    filePaths.push_back(cBoxBasePath);
    std::string cBoxRedPath = cornellBoxDirPath + "\\cbox_red.obj";
    filePaths.push_back(cBoxRedPath);
    std::string cBoxGreenPath = cornellBoxDirPath + "\\cbox_green.obj";
    filePaths.push_back(cBoxGreenPath);
    std::string smallBoxPath = cornellBoxDirPath + "\\small_box.obj";
    filePaths.push_back(smallBoxPath);
    std::string largeBoxPath = cornellBoxDirPath + "\\large_box.obj";
    filePaths.push_back(largeBoxPath);
    std::string lightPanelPath = cornellBoxDirPath + "\\light.obj";
    filePaths.push_back(lightPanelPath);
    std::string bunnyPath = cornellBoxDirPath + "\\bunny_low_poly.obj";
    filePaths.push_back(bunnyPath);
    std::string dragonPath = cornellBoxDirPath + "\\dragon_low_poly.obj";
    filePaths.push_back(dragonPath);

    // textures paths
    std::string bricksJpgPath = texturesPathStr + "\\bricks.jpg";
    filePaths.push_back(bricksJpgPath);
    std::string greenAlgPngPath =
        texturesPathStr + "\\green-alginate-cescg.png";
    filePaths.push_back(greenAlgPngPath);

    checkFilesExist(filePaths);

    // create materials
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.5f),
                           glm::vec4(0.0f));
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(1.0f, 0.0f, 0.0f),
                           glm::vec4(0.0f), TextureType::BITMAP);
    materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.0f, 1.0f, 0.0f),
                           glm::vec4(0.0f), TextureType::BITMAP);
    materials.emplace_back(MaterialType::EMITTER, glm::vec3(40.0f),
                           glm::vec4(0.0f));

    // load meshes
    auto cBoxBaseMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxBaseMesh->load(cBoxBasePath);
    auto cBoxBaseMeshIndex = addMesh(cBoxBaseMesh);

    auto cBoxRedMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxRedMesh->load(cBoxRedPath);
    auto cBoxRedMeshIndex = addMesh(cBoxRedMesh);
    meshIdToImagePath[cBoxRedMeshIndex] = bricksJpgPath;

    auto cBoxGreenMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxGreenMesh->load(cBoxGreenPath);
    auto cBoxGreenMeshIndex = addMesh(cBoxGreenMesh);
    meshIdToImagePath[cBoxGreenMeshIndex] = greenAlgPngPath;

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

    // create graphics objects, can reuse materials and meshes arbitrarily
    objects.emplace_back(cBoxBaseMeshIndex, 0, glm::mat4(1.0f));
    objects.emplace_back(cBoxRedMeshIndex, 1, glm::mat4(1.0f));
    objects.emplace_back(cBoxGreenMeshIndex, 2, glm::mat4(1.0f));
    objects.emplace_back(smallBoxMeshIndex, 0, glm::mat4(1.0f));

    auto smallBox2Transform = glm::scale(
        glm::translate(glm::mat4(1.0f), glm::vec3(-10.0f, 0.0f, 0.0f)),
        glm::vec3(0.5f));
    objects.emplace_back(smallBoxMeshIndex, 0, smallBox2Transform);

    objects.emplace_back(bunnyMeshIndex, 0, glm::mat4(1.0f));
    objects.emplace_back(largeBoxMeshIndex, 0, glm::mat4(1.0f));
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
                                    const glm::vec3 &albedo,
                                    const TextureType textureType,
                                    const int hasTexCoord) {
    TopLevelLeafNode topLevelLeafNode;
    topLevelLeafNode.model = model;
    topLevelLeafNode.inverseModel = glm::inverse(model);
    topLevelLeafNode.mainProperties = glm::vec<4, int>(
        nodesConsumed,
        static_cast<std::underlying_type_t<MaterialType>>(materialType),
        static_cast<std::underlying_type_t<TextureType>>(textureType),
        hasTexCoord);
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
        const int hasTexCoord = object.mesh->hasTexCoord() ? 1 : -1;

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
                                    material.albedo, material.textureType,
                                    hasTexCoord);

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
                                    material.albedo, material.textureType,
                                    hasTexCoord);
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

void Scene::controlScene() {
    std::stringstream msg;
    for (const auto &graphicsObj : objects) {
        if (!graphicsObj.mesh->isMeshUsable()) {
            msg << "Mesh (id=" << graphicsObj.meshId << ") is not usable.";
            msg << " Please make sure that it has vertices, and normals.";
            throw std::runtime_error(msg.str());
        }
    }

    if (meshIdToImagePath.size() > MAX_TEXTURES) {
        msg << "Textures in the scene exceeds the maximum amount (="
            << MAX_TEXTURES << ") of allowed of textures.";
        throw std::runtime_error(msg.str());
    }

    // TODO ...
}

void Scene::addDefaultTextures() {
    const auto texturesSize = meshIdToImagePath.size();
    if (texturesSize == MAX_TEXTURES) {
        return;
    }

    // currentPath should be project root
    const auto currentPath = std::filesystem::current_path();
    const std::string texturesPathStr{currentPath.string() +
                                      std::string("\\textures")};
    checkDirectoryExist(texturesPathStr);

    const std::string nonePngPath = texturesPathStr + "\\none.png";
    checkFileExist(nonePngPath);
    for (int i = texturesSize; i < MAX_TEXTURES; ++i) {
        meshIdToImagePath[texturesSize + i] = nonePngPath;
    }
}

void Scene::updateSceneTime() {
    auto now = std::chrono::high_resolution_clock::now();
    sceneData.time =
        std::chrono::duration<float, std::milli>(now - startTime).count();
}
