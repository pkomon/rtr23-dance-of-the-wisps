#include "scene.h"

Scene::Scene() {
    meshTypeToPositions.insert({MeshTypes::GROUND, {}});
    meshTypeToPositions.insert({MeshTypes::GIRL, {}});
    meshTypeToPositions.insert({MeshTypes::SKULL, {}});

    meshTypeToPositions[MeshTypes::GROUND].push_back(
        glm::vec3(10.0f, 0.0f, 0.0f));
    meshTypeToPositions[MeshTypes::GIRL].push_back(
        glm::vec3(17.0f, 0.0f, 0.0f));
    meshTypeToPositions[MeshTypes::SKULL].push_back(
        glm::vec3(15.0f, -5.0f, 0.0f));
    meshTypeToPositions[MeshTypes::SKULL].push_back(
        glm::vec3(15.0f, 5.0f, 0.0f));
}