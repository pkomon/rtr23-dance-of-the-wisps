#pragma once

#include "config.h"

class Scene {
public:
    Scene();

    std::unordered_map<MeshTypes, std::vector<glm::vec3>> meshTypeToPositions;
};
