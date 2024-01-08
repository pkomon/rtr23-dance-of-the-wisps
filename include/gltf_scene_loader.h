#pragma once

#include "scene_loader.h"
#include "transform.h"

/*implementation for loading binary GLTF2.0 files (usually .glb extension)*/
class GltfSceneLoader : public SceneLoader {
public:
    std::unique_ptr<Scene> loadFromFile(const std::filesystem::path &path) override;

    int width;
    int height;

private:
    static void logModelStats(const tinygltf::Model &model);

    static tinygltf::Model loadGltfModel(const std::filesystem::path &path);

    static glm::mat4 getTransformFromGltfNodeAsMat4(const tinygltf::Node &node);
    static Transform getTransformFromGltfNodeAsTransform(const tinygltf::Node &node);


    static Camera getCameraFromGltfNode(const tinygltf::Node &node, const tinygltf::Camera &gltfCamera);

    static std::shared_ptr<AbstractMesh> createMeshFromGltfMesh(const tinygltf::Mesh &mesh,
                                                                const tinygltf::Model &model);

    static Material getMaterialFromGltfMaterial(const tinygltf::Material &gltfMaterial,
                                                const std::map<size_t, TextureId> &gltfTextureIndexToSceneTextureIndex);

    static std::unique_ptr<TextureData> getTextureDataFromGltfTexture(const tinygltf::Texture &texture,
                                                                      const tinygltf::Model &model);

    static std::unique_ptr<TargetAnimatorBase>
    getTargetAnimatorFromGltfAnimation(const tinygltf::Animation &gltfAnimation,
                                       const tinygltf::AnimationChannel &gltfAnimationChannel,
                                       const tinygltf::Model &model,
                                       const std::map<std::size_t, GraphicsObjectId> &gltfNodeIndexToGraphicsObjectId,
                                       Scene* scene,
                                       size_t gltfCameraNodeIndex);
};
