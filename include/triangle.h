#pragma once

#include "config.h"
#include "bounding_box.h"

/**
 * @brief Represents a triangle. See also compute shader representation.
 */
struct Triangle {
    alignas(16) glm::vec3 cornerA;
    alignas(16) glm::vec3 cornerB;
    alignas(16) glm::vec3 cornerC;
    alignas(16) glm::vec3 normalA;
    alignas(16) glm::vec3 normalB;
    alignas(16) glm::vec3 normalC;
    alignas(8) glm::vec2 texCoordA;
    alignas(8) glm::vec2 texCoordB;
    alignas(8) glm::vec2 texCoordC;

    BoundingBox getBoundingBox() const;
    float getArea() const;
};
