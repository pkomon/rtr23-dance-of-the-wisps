#pragma once

#include "config.h"

/**
 * @brief Represents a sphere. See also compute shader representation.
 * @deprecated
 * The use case for the genericProperty are:
 * 1. Parameter for material type:
 *  - MaterialType.DIFFUSE: no use case.
 *  - MaterialType.METAL:
 *    - x: Fuzz.
 *    - Rest: Padding.
 */
struct Sphere {
    alignas(16) glm::vec3 center;
    alignas(4) float radius;
    alignas(16) glm::vec3 albedo;
    alignas(4) int materialType;
    alignas(16) glm::vec4 genericProperty;
};
