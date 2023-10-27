#pragma once

#include "config.h"

class BoundingBox {
public:
    glm::vec3 minCorner = glm::vec3(std::numeric_limits<float>::infinity());
    glm::vec3 maxCorner = glm::vec3(-std::numeric_limits<float>::infinity());

    /**
     * @param p point used to retrieve the continuous position of a point
     * @return VectorType the continuous position of a point relative to the
     * corners of the bounding box (e.g. point at the minimum corner has
     * offset (0, 0, 0) and a point at the maximum corner has offset (1, 1, 1) )
     * @note code taken from: Matt Pharr, Wenzel Jakob, and Greg Humphreys.
     * 2016. Physically Based Rendering: From Theory to Implementation
     * (3rd ed.). Morgan Kaufmann Publishers Inc., San Francisco, CA, USA.
     * @ref
     * https://www.pbr-book.org/3ed-2018/Geometry_and_Transformations/Bounding_Boxes#Bounds3::Offset
     * "PBRT::Bounds::Offset"
     */
    glm::vec3 offset(const glm::vec3 &p) const;
    /**
     * @return diagonal vector of the bounding box
     */
    glm::vec3 diagonal() const;
    /**
     * @return the n - 1 dimensional volume of the boundary
     */
    float surfaceArea() const;
    /**
     * @return index of the largest axis
     */
    uint32_t largestAxis() const;
    /**
     * @return true if bounding box has a volume, false otherwise
     */
    bool hasVolume() const;
    /**
     * @return centroid of the bounding box
     */
    glm::vec3 centroid() const;

    /**
     * @return merged bounding box
     */
    static BoundingBox Merge(const BoundingBox &bBox0,
                             const BoundingBox &bBox1);
    /**
     * @return merged bounding box
     */
    static BoundingBox Merge(const BoundingBox &bBox0, const glm::vec3 &p);

    static BoundingBox Transform(const glm::mat4& transform, const BoundingBox& bBox);
};
