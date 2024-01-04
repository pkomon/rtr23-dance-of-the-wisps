#pragma once

#include "config.h"
#include "scene.h"

#include "tiny_gltf.h"

/*interface for loading a scene from file*/
class SceneLoader {
public:
    virtual std::unique_ptr<Scene> loadFromFile(const std::filesystem::path &path) = 0;
};
