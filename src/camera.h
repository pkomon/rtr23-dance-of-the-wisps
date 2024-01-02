#pragma once

#include "config.h"

class DynamicSceneData; // forward declaration

class Camera {
public:
    Camera() = default;
    Camera(DynamicSceneData &dynamicSceneData);

    // need to call update() after changing any of these values
    glm::vec3 position;
    glm::vec3 lookAt; // only gives camera orientation
    float focusDistance = 100.0f;
    glm::vec3 viewUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float verticalFov = 35.0f; // in degrees
    float defocusAngle = 0.0f;
    int width;
    int height;

    // updates base vectors and DynamicSceneData according to fields
    void updateDynamicSceneData();

    void translateLocal(const glm::vec3 &translation);

    DynamicSceneData *dynamicSceneData = nullptr;

private:
    glm::vec3 w, u, v;
};