#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"
#include <sstream>
#include <unordered_set>
#include <map>

#include <numeric>

void fillGraphicsObjectPointers();

Scene::Scene(int width, int height) : width(width), height(height) {
    textures.reserve(MAX_TEXTURES);
}

void Scene::setCamera(const Camera &camera) {
    this->camera = camera;
    this->camera.dynamicSceneData = &this->dynamicSceneData;
    this->camera.updateDynamicSceneData();
}
Camera &Scene::getCamera() { return camera; }

std::vector<uint32_t>
Scene::updateTriangleIndices(const std::vector<uint32_t> &newIndices,
                             const bool applyTransform) {
    if (!applyTransform) {
        // just add all new indices
        staticSceneData.triangleIndices.insert(std::end(staticSceneData.triangleIndices),
                                               std::begin(newIndices), std::end(newIndices));
        return newIndices;
    }

    // apply offset (this->staticSceneData.triangleIndices.size()) to each new index
    auto offSetIndices = [&](uint32_t i) {
        return (uint32_t)staticSceneData.triangleIndices.size() + i;
    };
    std::vector<uint32_t> indices(newIndices.size());
    std::transform(newIndices.begin(), newIndices.end(), indices.begin(),
                   offSetIndices);
    staticSceneData.triangleIndices.insert(std::end(staticSceneData.triangleIndices), std::begin(indices),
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
        staticSceneData.bottomLevelBVH[nodesConsumed + i] = nodeToUpdate;
        ++i;
    }

    // lastly we need to update nodesConsumed and triangleIndexConsumed with the
    // used amount nodes and triangles
    nodesConsumed += nodesUsed;
    triangleIndexConsumed += trianglesSize;
}

void Scene::updateTopLevelLeafNodes(
    const int bottomLevelBvhRootIndex, const glm::mat4 &model,
    const GraphicsObjectId graphicsObjectId, const MaterialType materialType,
    const glm::vec4 &genericProperty, const glm::vec4 &genericProperty2,
    const glm::vec3 &albedo, const TextureType textureType,
    const int hasTexCoord) {
    TopLevelLeafNode topLevelLeafNode;
    topLevelLeafNode.model = model;
    topLevelLeafNode.inverseModel = glm::inverse(model);
    topLevelLeafNode.mainProperties = glm::vec<4, int>(
        bottomLevelBvhRootIndex,
        static_cast<std::underlying_type_t<MaterialType>>(materialType),
        static_cast<std::underlying_type_t<TextureType>>(textureType),
        hasTexCoord);
    topLevelLeafNode.genericProperty = genericProperty;
    topLevelLeafNode.genericProperty2 = genericProperty2;
    topLevelLeafNode.albedo = glm::vec4(albedo.x, albedo.y, albedo.z, 0.0);
    staticSceneData.graphicsObjectIdToTopLevelLeafNode.insert(
        std::pair<MeshId, TopLevelLeafNode>(graphicsObjectId, topLevelLeafNode));
}

/*void Scene::initDataStructures() {
    fillGraphicsObjectPointers();
}*/

void Scene::fillGraphicsObjectPointers() {
    // fill pointers in graphics objects
    // TODO ugly, better solution
    for (auto &object : objects) {
        object.mesh = meshes[object.meshId].get();
        object.material = &materials[object.materialId];
    }
}

void Scene::buildTopLevelBvh() {
    // build top level BVH
    BVH bvh(1, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(objects);
    staticSceneData.objMeshIndices.swap(bvh.primitiveIndices);
    staticSceneData.topLevelBVH.swap(bvh.linearBVHNodes);
}

void Scene::initBVHsAndTriangleData() {

    fillGraphicsObjectPointers();

    // beware the importance of sequence of events
    // further encapsulation requires cross-references etc. (avoiding for now)
    size_t totalNodes = 0;

    for (const auto &bottomLevelBvh : bottomLevelBVHs) {
        totalNodes += bottomLevelBvh.linearBVHNodes.size();
    }
    staticSceneData.bottomLevelBVH = std::vector<LinearBVHNode>(totalNodes);

    auto nodesConsumed = 0;
    auto triangleIndexConsumed = 0;
    std::vector<int> bottomLevelRootNodeIndex(meshes.size());
    std::vector<int> firstTriangleIndex(meshes.size());
    std::vector<int> lastTriangleIndex(meshes.size());
    for (MeshId meshId = 0; meshId < meshes.size(); meshId++) {
        auto& mesh = meshes[meshId];
        auto& meshBvh = bottomLevelBVHs[meshId];

        // collect triangles
        for (const auto &triangle : mesh->getTriangleList()) {
            staticSceneData.triangles.push_back(triangle);
        }

        // save first triangle index, last triangle index and bottom-level root node index
        firstTriangleIndex[meshId] = staticSceneData.triangleIndices.size();
        lastTriangleIndex[meshId] = firstTriangleIndex[meshId] + meshBvh.primitiveIndices.size() - 1;
        bottomLevelRootNodeIndex[meshId] = nodesConsumed;

        // append triangle indices - appends indices to staticSceneData.triangleIndices
        updateTriangleIndices(meshBvh.primitiveIndices, true);

        // update bottom level nodes - appends nodes nodes to staticSceneData.bottomLevelBVH
        updateBottomLevelBVHNodes(meshBvh.linearBVHNodes,
                                  nodesConsumed, triangleIndexConsumed,
                                  meshBvh.primitiveIndices.size());
    }

    // update top level-leaf nodes for each graphics object
    //  - insert emitter data if node has emitter material
    //  - set top-level leaf node transform and material properties
    for (size_t graphicsObjectId = 0; graphicsObjectId < objects.size(); graphicsObjectId++) {
        const auto &object = objects[graphicsObjectId];
        const auto &material = materials[object.materialId];

        const int hasTexCoord = object.mesh->hasTexCoord() ? 1 : -1;

        // if graphics object has emitter material, need to update emitter data too
        if (material.type == MaterialType::EMITTER) {
            EmitterData emitter;
            int firstTriangleIdx = firstTriangleIndex[object.meshId];
            int endTriangleIdx = lastTriangleIndex[object.meshId];
            emitter.properties = glm::vec4(firstTriangleIdx,
                                           endTriangleIdx,
                                           meshes[object.meshId]->getArea(),
                                           graphicsObjectId);
            staticSceneData.emitterData.push_back(emitter);
        }

        updateTopLevelLeafNodes(bottomLevelRootNodeIndex[object.meshId],
                                object.transform.getMatrix(), graphicsObjectId,
                                material.type, material.genericProperty,
                                material.genericProperty2, material.albedo,
                                material.textureType, hasTexCoord);
    }

    buildTopLevelBvh();
}

MeshId Scene::addMesh(const std::shared_ptr<AbstractMesh> &mesh) {
    BVH bvh(2, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(mesh->getTriangleList());
    meshes.push_back(mesh);
    bottomLevelBVHs.push_back(bvh);
    return meshes.size() - 1;
}

MaterialId Scene::addMaterial(const Material &material) {
    materials.push_back(material);
    return materials.size() - 1;
}

BoundingBox GraphicsObject::getBoundingBox() const {
    return BoundingBox::Transform(transform.getMatrix(), mesh->getBoundingBox());
}

GraphicsObject::GraphicsObject(MeshId meshId, MaterialId materialId, const Transform &transform):
    meshId(meshId),
    materialId(materialId),
    transform(transform)
{}

void Scene::validateScene() {
    std::stringstream msg;
    for (const auto &graphicsObj : objects) {
        if (!graphicsObj.mesh->isMeshUsable()) {
            msg << "Mesh (id=" << graphicsObj.meshId << ") is not usable.";
            msg << " Please make sure that it has vertices, and normals.";
            throw std::runtime_error(msg.str());
        }
    }

    if (textures.size() > MAX_TEXTURES) {
        msg << "Textures in the scene exceeds the maximum amount (="
            << MAX_TEXTURES << ") of allowed of textures.";
        throw std::runtime_error(msg.str());
    }

    // TODO ...
}

void Scene::addDefaultTextures() {
    const auto texturesSize = textures.size();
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

    for (int i = texturesSize; i < MAX_TEXTURES; i++) {
        addTexture(std::make_unique<FileTextureData>(nonePngPath));
    }
}

void Scene::updateSceneTime() {
    auto now = std::chrono::high_resolution_clock::now();
    dynamicSceneData.time =
        std::chrono::duration<float, std::milli>(now - startTime).count();
}

GraphicsObjectId Scene::addGraphicsObject(GraphicsObject object) {
    objects.push_back(object);
    return objects.size() - 1;
}

void Scene::addTargetAnimator(std::unique_ptr<TargetAnimatorBase> targetAnimator) {
    targetAnimators.push_back(std::move(targetAnimator));
}

TextureId Scene::addTexture(std::unique_ptr<TextureData> textureData) {
    textures.push_back(std::move(textureData));
    return textures.size() - 1;
}

DynamicSceneData &Scene::getDynamicSceneData() {
    return dynamicSceneData;
}

const DynamicSceneData &Scene::getDynamicSceneData() const {
    return dynamicSceneData;
}

const StaticSceneData &Scene::getStaticSceneData() const {
    return staticSceneData;
}

void Scene::update() {
    updateSceneTime();

    bool anyAnimationApplied = false;
    for (const auto& targetAnimatorPtr : targetAnimators) {
        anyAnimationApplied |=
            targetAnimatorPtr->apply(dynamicSceneData.time / 1000.0f);
    }

    camera.updateDynamicSceneData();
    for (GraphicsObjectId id = 0; id < objects.size(); id++) {
        const auto& graphicsObject = objects[id];
        auto& topLevelLeafNode = staticSceneData.graphicsObjectIdToTopLevelLeafNode[id];
        auto transformMatrix = graphicsObject.transform.getMatrix();
        topLevelLeafNode.model = transformMatrix;
        topLevelLeafNode.inverseModel = glm::inverse(transformMatrix);
    }

    if (anyAnimationApplied) {
        // if the objects move, we cannot accumulate previous renders
        dynamicSceneData.numStillRenders = 0;
        buildTopLevelBvh();
    }
}

std::vector<std::unique_ptr<TextureData>> &Scene::getTextures() {
    return textures;
}

GraphicsObject &Scene::getGraphicsObject(GraphicsObjectId id) {
    return objects.at(id);
}
