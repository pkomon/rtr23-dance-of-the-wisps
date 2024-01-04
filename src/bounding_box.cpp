#include "bounding_box.h"

glm::vec3 BoundingBox::offset(const glm::vec3 &p) const {
    glm::vec3 o = p - minCorner;
    if (maxCorner[0] > minCorner[0]) {
        o[0] /= maxCorner[0] - minCorner[0];
    }
    if (maxCorner[1] > minCorner[1]) {
        o[1] /= maxCorner[1] - minCorner[1];
    }
    if (maxCorner[2] > minCorner[2]) {
        o[2] /= maxCorner[2] - minCorner[2];
    }
    return o;
}

glm::vec3 BoundingBox::diagonal() const { return maxCorner - minCorner; }

float BoundingBox::surfaceArea() const {
    auto d = diagonal();
    return 2.0f * (d.x * d.y + d.x * d.z + d.y * d.z);
}

uint32_t BoundingBox::largestAxis() const {
    auto d = diagonal();
    if (d.x > d.y && d.x > d.z) {
        return 0;
    } else if (d.y > d.z) {
        return 1;
    } else {
        return 2;
    }
}

bool BoundingBox::hasVolume() const {
    return (maxCorner.x > minCorner.x && maxCorner.y > minCorner.y &&
            maxCorner.z > minCorner.z);
}

glm::vec3 BoundingBox::centroid() const {
    return (maxCorner + minCorner) * 0.5f;
}

BoundingBox BoundingBox::Merge(const BoundingBox &bBox0,
                               const BoundingBox &bBox1) {
    BoundingBox result;
    result.minCorner = glm::min(bBox0.minCorner, bBox1.minCorner);
    result.maxCorner = glm::max(bBox0.maxCorner, bBox1.maxCorner);
    return result;
}

BoundingBox BoundingBox::Merge(const BoundingBox &bBox, const glm::vec3 &p) {
    BoundingBox result;
    result.minCorner = glm::min(bBox.minCorner, p);
    result.maxCorner = glm::max(bBox.maxCorner, p);
    return result;
}

//TODO in future: this is only an approximation to the tightest bounding box possible
// we would get best possible aabb by actually transforming the mesh and recomputing the bounding box entirely
BoundingBox BoundingBox::Transform(const glm::mat4 &transform,
                                   const BoundingBox &bBox) {
    auto result = BoundingBox(glm::vec3(std::numeric_limits<float>::infinity()),
                              glm::vec3(-std::numeric_limits<float>::infinity()));

    std::array<glm::vec3, 8> corners = {
        bBox.minCorner,
         { bBox.minCorner.x, bBox.minCorner.y, bBox.maxCorner.z },
         { bBox.minCorner.x, bBox.maxCorner.y, bBox.minCorner.z },
         { bBox.maxCorner.x, bBox.minCorner.y, bBox.minCorner.z },
         { bBox.minCorner.x, bBox.maxCorner.y, bBox.maxCorner.z },
         { bBox.maxCorner.x, bBox.minCorner.y, bBox.maxCorner.z },
         { bBox.maxCorner.x, bBox.maxCorner.y, bBox.minCorner.z },
         bBox.maxCorner
    };

    for (const auto& corner : corners) {
        auto transformedCorner = glm::vec3(transform * glm::vec4(corner, 1.0f));
        result = BoundingBox::Merge(result, transformedCorner);
    }

    return result;
}
