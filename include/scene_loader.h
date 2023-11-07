#pragma once

#include "config.h"
#include "scene.h"

#include "tiny_gltf.h"

/*interface for loading a scene from disk*/
class SceneLoader {
public:
    virtual Scene loadFromFile(const std::filesystem::path &path) = 0;

};

/*implementation for loading binary GLTF2.0 files (usually .glb extension)*/
class GltfSceneLoader : public SceneLoader {
public:
    Scene loadFromFile(const std::filesystem::path &path) override;
private:
    static void logModelStats(const tinygltf::Model &model);
};