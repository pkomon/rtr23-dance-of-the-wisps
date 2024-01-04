#include "transform.h"

#include "glm/gtc/quaternion.hpp"
#include "glm/ext/quaternion_geometric.hpp"
#include "glm/gtc/matrix_transform.hpp"

void Transform::lookAt(glm::vec3 point, glm::vec3 up) {
    // TODO fix bug: breaks if (point - translation) is parallel to up (or rather, reverses quat rotation, I think)
    rotation = glm::quatLookAt(glm::normalize(point - translation), up);
}

void Transform::translateLocal(glm::vec3 translation) {
    translateGlobal(transformDirection(translation));
}

void Transform::translateGlobal(glm::vec3 translation) {
    this->translation += translation;
}

void Transform::rotateLocal(glm::vec3 axis, float radians) {
    rotateGlobal(transformDirection(axis), radians);
}

void Transform::rotateGlobal(glm::vec3 axis, float radians) {
    this->rotation = glm::normalize(glm::angleAxis(radians, axis) * this->rotation);
}

glm::vec3 Transform::transformPoint(glm::vec3 point) const {
    return translation + rotation * point * scale;
}

glm::vec3 Transform::transformDirection(glm::vec3 direction) const {
    return rotation * direction;
}

glm::mat4 Transform::getMatrix() const {
    return glm::translate(glm::mat4(1.0f), translation)
           * glm::mat4(rotation)
           * glm::scale(glm::mat4(1.0f), scale);
}

glm::vec3 Transform::getLookAt() const {
    return glm::normalize(rotation * glm::vec3(0.0f, 0.0f, 1.0f));
}
