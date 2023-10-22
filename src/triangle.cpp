#include "triangle.h"

BoundingBox Triangle::getBoundingBox() const {
    BoundingBox result;
    result = BoundingBox::Merge(result, cornerA);
    result = BoundingBox::Merge(result, cornerB);
    result = BoundingBox::Merge(result, cornerC);
    return result;
}