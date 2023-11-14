#pragma once

#include "config.h"
#include "scene.h"

#include "tiny_gltf.h"

/*interface for loading a scene from disk*/
class SceneLoader {
public:
    virtual Scene* loadFromFile(const std::filesystem::path &path) = 0;

};

/*implementation for loading binary GLTF2.0 files (usually .glb extension)*/
class GltfSceneLoader : public SceneLoader {
public:
    Scene* loadFromFile(const std::filesystem::path &path) override;
private:
    static void logModelStats(const tinygltf::Model &model);

    static tinygltf::Model loadGltfModel(const std::filesystem::path &path);

    static glm::mat4 getTransformFromNodeAsMat4(const tinygltf::Node &node);

    static Camera getCameraFromNode(const tinygltf::Node &node, const tinygltf::Camera& gltfCamera);

    static std::shared_ptr<AbstractMesh> createMesh(const tinygltf::Mesh& mesh, const tinygltf::Model& model);
};