#include "triangle.h"

BoundingBox Triangle::getBoundingBox() const {
    BoundingBox result;
    result = BoundingBox::Merge(result, cornerA);
    result = BoundingBox::Merge(result, cornerB);
    result = BoundingBox::Merge(result, cornerC);
    return result;
}

float Triangle::getArea() const {
    return 0.5 * glm::length(glm::cross(cornerB - cornerA, cornerC - cornerA));
}
