#include "scene.h"

Scene::Scene() {

    // for (float z = 0; z <= 1.0f; z += 0.2f) {
    //     for (float x = -1.0; x < 1.0f; x += 0.2f) {
    //         for (float y = -1.0; y < 1.0f; y += 0.2f) {
    //             trianglePositions.push_back(glm::vec3(x, y, z));
    //         }
    //     }
    // }

    float x = -0.3f;
    for (float z = -1.0f; z <= 1.0f; z += 0.2f) {
        for (float y = -1.0f; y <= 1.0f; y += 0.2f) {
            trianglePositions.push_back(glm::vec3(x, y, z));
        }
    }

    x = 0.0f;
    for (float z = -1.0f; z <= 1.0f; z += 0.2f) {
        for (float y = -1.0f; y < 1.0f; y += 0.2f) {
            trianglePositions.push_back(glm::vec3(x, y, z));
        }
    }

    x = 0.3f;
    for (float z = -1.0f; z <= 1.0f; z += 0.2f) {
        for (float y = -1.0f; y < 1.0f; y += 0.2f) {
            trianglePositions.push_back(glm::vec3(x, y, z));
        }
    }
}