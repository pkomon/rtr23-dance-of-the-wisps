#include "animator.h"

#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>

template<>
void Animator<glm::vec3>::printInterpolationPoints() {
    for (auto value: regularlySampledValues) {
        std::cout << "(" << value.x << "," << value.y << "," << value.z << ") ";
    }
    std::cout << std::endl;
}

template<>
void Animator<glm::quat>::printInterpolationPoints() {
    for (auto value: regularlySampledValues) {
        const auto eulerAngles = glm::eulerAngles(value);
        std::cout << "(" << glm::degrees(eulerAngles.x) << ","
                  << glm::degrees(eulerAngles.y) << ","
                  << glm::degrees(eulerAngles.z) << ") ";
    }
    std::cout << std::endl;
}

template<>
glm::quat lerp<glm::quat>(const glm::quat &x, const glm::quat &y, float t) {
    return glm::slerp(x, y, t);
}


/**
 * Debugging utility function (should probably write actual unit tests but :shrug:)
 */
void test_animator() {
    Animator<float> animator;
    animator.interpolationType = InterpolationType::LINEAR;
    animator.setKeyframe(0.0f, 0.0f);
    animator.setKeyframe(1.0f, 2.0f);
    animator.setKeyframe(3.0f, 1.0f);
    animator.calculateInterpolationPoints();
    animator.printInterpolationPoints();

    Animator<glm::vec3> animatorVec3;
    animatorVec3.interpolationType = InterpolationType::LINEAR;
    animatorVec3.setKeyframe(0.0f, glm::vec3(0.0f));
    animatorVec3.setKeyframe(1.0f, glm::vec3(2.0f));
    animatorVec3.setKeyframe(3.0f, glm::vec3(1.0f));
    animatorVec3.calculateInterpolationPoints();
    animatorVec3.printInterpolationPoints();

    Animator<glm::quat> animatorQuat;
    animatorQuat.interpolationType = InterpolationType::LINEAR;
    animatorQuat.setKeyframe(0.0f, glm::quat(glm::vec3(0.0f)));
    animatorQuat.setKeyframe(1.0f, glm::quat(glm::vec3(0.0f, glm::radians(90.0f), 0.0f)));
    animatorQuat.setKeyframe(3.0f, glm::quat(glm::vec3(0.0f)));
    animatorQuat.calculateInterpolationPoints();
    animatorQuat.printInterpolationPoints();

    glm::vec3 testTarget;
    TargetAnimator<glm::vec3> targetAnimatorVec3(testTarget, animatorVec3);
    targetAnimatorVec3.apply(0);
    targetAnimatorVec3.apply(1);
    targetAnimatorVec3.apply(3);
    targetAnimatorVec3.apply(5);
    targetAnimatorVec3.apply(0.5);
    targetAnimatorVec3.apply(0.25);
    targetAnimatorVec3.apply(2);
}