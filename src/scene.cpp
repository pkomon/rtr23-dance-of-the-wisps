#include "scene.h"
#include "bvh.h"
#include "obj_mesh.h"
#include <sstream>
#include <unordered_set>

Scene::Scene(int width, int height) : width(width), height(height) {
    meshIdToTexture.reserve(MAX_TEXTURES);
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

void Scene::updateTopLevelLeafNodes(const int nodesConsumed,
                                    const glm::mat4 &model, const MeshId meshId,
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
    staticSceneData.meshIdToTopLevelLeafNode.insert(
        std::pair<MeshId, TopLevelLeafNode>(meshId, topLevelLeafNode));
}

void Scene::initBVHsAndTriangleData() {
    // fill pointers in graphics objects
    // TODO ugly, better solution
    for (auto &object : objects) {
        object.mesh = meshes[object.meshId].get();
        object.material = &materials[object.materialId];
    }

    // beware the importance of sequence of events
    // further encapsulation requires cross-references etc. (avoiding for now)
    size_t totalNodes = 0;

    std::vector<MeshId> meshIdsInOrder;
    std::unordered_set<MeshId> meshIdsUsed;
    for (const auto &object : objects) {
        meshIdsUsed.insert(object.meshId);
    }
    for (auto meshId : meshIdsUsed) {
        totalNodes += bottomLevelBVHs[meshId].linearBVHNodes.size();
    }
    staticSceneData.bottomLevelBVH = std::vector<LinearBVHNode>(totalNodes);

    auto nodesConsumed = 0;
    auto triangleIndexConsumed = 0;

    // for mesh id, contains object index of object that first used the mesh
    std::unordered_map<MeshId, GraphicsObjectId> meshIdToObjectId;
    std::unordered_set<GraphicsObjectId> objectIndicesMissed;
    for (size_t i = 0; i < objects.size(); i++) {
        auto &object = objects[i];
        auto &material = materials[object.materialId];

        bool meshAlreadyUsed = meshIdToObjectId.contains(object.meshId);
        const int hasTexCoord = object.mesh->hasTexCoord() ? 1 : -1;

        if (!meshAlreadyUsed) {
            auto &bottomLevelBvh = bottomLevelBVHs[object.meshId];

            for (const auto &triangle :
                 meshes[object.meshId]->getTriangleList()) {
                staticSceneData.triangles.push_back(triangle);
            }

            if (material.type == MaterialType::EMITTER) {
                EmitterData emitter;
                int firstTriangleIdx = staticSceneData.triangleIndices.size();
                int endTriangleIdx =
                    firstTriangleIdx +
                    bottomLevelBVHs[object.meshId].primitiveIndices.size() - 1;
                emitter.properties =
                    glm::vec4(firstTriangleIdx, endTriangleIdx,
                              meshes[object.meshId]->getArea(), i);
                staticSceneData.emitterData.push_back(emitter);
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
                staticSceneData.meshIdToTopLevelLeafNode[firstUsageObjectId].mainProperties.x;
            updateTopLevelLeafNodes(existingNodeStart, object.transform, i,
                                    material.type, material.genericProperty,
                                    material.albedo, material.textureType,
                                    hasTexCoord);
        }
    }

    // build top level BVH
    BVH bvh(1, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(objects);
    staticSceneData.objMeshIndices.swap(bvh.primitiveIndices);
    staticSceneData.topLevelBVH.swap(bvh.linearBVHNodes);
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
    return BoundingBox::Transform(transform, mesh->getBoundingBox());
}

GraphicsObject::GraphicsObject(MeshId meshId, MaterialId materialId, glm::mat4 transform):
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

    if (meshIdToTexture.size() > MAX_TEXTURES) {
        msg << "Textures in the scene exceeds the maximum amount (="
            << MAX_TEXTURES << ") of allowed of textures.";
        throw std::runtime_error(msg.str());
    }

    // TODO ...
}

void Scene::addDefaultTextures() {
    const auto texturesSize = meshIdToTexture.size();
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

    addTexture(std::make_unique<FileTextureData>(nonePngPath));
    auto textureDataLoaderPointer = availableTextures.back().get();
    for (int i = texturesSize; i < MAX_TEXTURES; ++i) {
        meshIdToTexture[texturesSize + i] = textureDataLoaderPointer;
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
    availableTextures.push_back(std::move(textureData));
    return availableTextures.size() - 1;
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

void Scene::updateAnimators() {
    for (const auto& targetAnimatorPtr : targetAnimators) {
        targetAnimatorPtr->apply(dynamicSceneData.time / 1000.0f);
    }
    camera.updateDynamicSceneData();
}
