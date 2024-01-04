#pragma once

#include "glm/vec3.hpp"
#include "glm/gtc/quaternion.hpp"

class Transform {

public:
    // point has to be normalized
    void lookAt(glm::vec3 point, glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f));

    void translateLocal(glm::vec3 translation);

    void translateGlobal(glm::vec3 translation);

    void rotateLocal(glm::vec3 axis, float radians);

    void rotateGlobal(glm::vec3 axis, float radians);

    glm::vec3 transformPoint(glm::vec3 point) const;

    glm::vec3 transformDirection(glm::vec3 direction) const;

    glm::mat4 getMatrix() const;

    glm::vec3 getLookAt() const;

public:
    glm::vec3 translation = glm::vec3(0.0f);
    glm::quat rotation = glm::quat(glm::vec3(0.0f));
    glm::vec3 scale = glm::vec3(1);
};
