#pragma once

#include "config.h"
#include "bounding_box.h"

/**
 * @brief Represents a triangle. See also compute shader representation.
 * 
 * The use case for the genericProperty are:
 * 1. Parameter for material type:
 *  - MaterialType.DIFFUSE: no use case.
 *  - MaterialType.METAL:
 *    - x: Fuzz.
 *    - Rest: Padding.
 */
struct Triangle {
    alignas(16) glm::vec3 cornerA;
    alignas(16) glm::vec3 cornerB;
    alignas(16) glm::vec3 cornerC;
    alignas(16) glm::vec3 albedo;
    alignas(4) int materialType;
    alignas(16) glm::vec4 genericProperty;
    alignas(16) glm::vec3 normalA;
    alignas(16) glm::vec3 normalB;
    alignas(16) glm::vec3 normalC;

    BoundingBox getBoundingBox() const;
};
