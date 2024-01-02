#include "camera.h"

#include "scene.h"

Camera::Camera(DynamicSceneData &dynamicSceneData) : dynamicSceneData(&dynamicSceneData) {}

void Camera::updateDynamicSceneData() {
    if (dynamicSceneData == nullptr) {
        throw std::runtime_error("cannot update camera: no scene data assigned");
    }

    // TODO keep track of changes since last update and only do necessary
    // calculations

    float theta = glm::radians(verticalFov);
    float h = tanf(theta / 2.0f);

    float viewportHeight = 2.0f * h * focusDistance;
    float viewportWidth = viewportHeight * (static_cast<float>(width) /
                                            static_cast<float>(height));

    w = glm::normalize(position - lookAt);
    u = glm::normalize(glm::cross(viewUp, w));
    v = glm::cross(w, u);

    auto viewportHorizontal = viewportWidth * u;
    auto viewportVertical = viewportHeight * -v;

    auto pixelDeltaU = viewportHorizontal / static_cast<float>(width);
    auto pixelDeltaV = viewportVertical / static_cast<float>(height);

    auto viewportUpperLeft = position - (focusDistance * w) -
                             (viewportHorizontal / 2.0f) -
                             (viewportVertical / 2.0f);
    auto camPixel00Location =
            viewportUpperLeft + 0.5f * (pixelDeltaU + pixelDeltaV);

    auto defocusRadius =
            focusDistance * tanf(glm::radians(defocusAngle / 2.0f));
    auto camDefocusDiskHorizontal = u * defocusRadius;
    auto camDefocusDiskVertical = v * defocusRadius;

    // update cpu-side of shader data (which will be used to update GPU-side on
    // next frame)
    dynamicSceneData->camPosition = position;
    dynamicSceneData->pixelDeltaU = pixelDeltaU;
    dynamicSceneData->pixelDeltaV = pixelDeltaV;
    dynamicSceneData->camPixel00Location = camPixel00Location;
    dynamicSceneData->defocusAngle = defocusAngle;
    dynamicSceneData->camDefocusDiskHorizontal = camDefocusDiskHorizontal;
    dynamicSceneData->camDefocusDiskVertical = camDefocusDiskVertical;
}

void Camera::translateLocal(const glm::vec3 &translation) {
    auto globalTranslation =
            translation.x * u + translation.y * v + translation.z * w;
    this->position += globalTranslation;
    this->lookAt += globalTranslation;
}
