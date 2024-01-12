#pragma once

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "glm/vec3.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/gtx/compatibility.hpp"

template<typename T>
T lerp(const T &x, const T &y, float t) {
    return glm::lerp(x, y, t);
}

template<>
glm::quat lerp<glm::quat>(const glm::quat &x, const glm::quat &y, float t);

/**
 * Cubic is actually a Catmull-Rom spline.
 * We are not using any tangent information (right now) but "guess" tangents from the values themselves.
 */
enum class InterpolationType {
    LAST_KEYFRAME,
    LINEAR,
    CUBIC
};

/**
 * Class template for interpolating values using keyframes.
 * @tparam ValueT type of value that should be interpolated
 */
template<typename ValueT>
class Animator {
public:
    const float interpolationInterval = 0.1f;
    InterpolationType interpolationType = InterpolationType::LAST_KEYFRAME;

    ValueT getValue(float time) {
        const int currentIndex = std::floor(time / interpolationInterval);

        if (currentIndex >= regularlySampledValues.size() - 1) {
            return regularlySampledValues.back();
        }

        const auto valueBefore = regularlySampledValues.at(currentIndex);
        const auto valueAfter = regularlySampledValues.at(currentIndex + 1);
        const float u = (time - interpolationInterval * currentIndex) / interpolationInterval;
        return lerp<ValueT>(valueBefore, valueAfter, u);
    }

    void setKeyframe(float time, ValueT value) {
        keyframes.emplace_back(time, value);
    }

    void calculateInterpolationPoints() {
        if (interpolationType == InterpolationType::LAST_KEYFRAME) {
            calculateInterpolationPointsLastKeyframe(interpolationInterval);
        } else if (interpolationType == InterpolationType::LINEAR) {
            calculateInterpolationPointsLinear(interpolationInterval);
        } else if (interpolationType == InterpolationType::CUBIC) {
            calculateInterpolationPointsCubic(interpolationInterval);
        }
    }

    /**
     * Debugging helper.
     */
    void printInterpolationPoints() {
        for (auto value: regularlySampledValues) {
            std::cout << value << " ";
        }
        std::cout << std::endl;
    }

private:
    struct Keyframe {
        float time;
        ValueT value;
    };

    std::vector<Keyframe> keyframes;
    std::vector<ValueT> regularlySampledValues;

    void validateKeyframes() {
        if (keyframes.size() < 2) {
            throw std::runtime_error("animation must have at least 2 keyframes");
        }

        if (keyframes.front().time != 0.0f) {
            throw std::runtime_error("animation must contain keyframe at time 0");
        }

        for (std::size_t i = 0; i < keyframes.size() - 1; i++) {
            if (keyframes[i].time == keyframes[i + 1].time) {
                throw std::runtime_error("animation contains two or more keyframes for the same time");
            }
        }
    }

    void sortKeyframes() {
        auto keyframeTimeLess = [](const Keyframe &a, const Keyframe &b) { return a.time < b.time; };
        std::sort(keyframes.begin(), keyframes.end(), keyframeTimeLess);
    }

    void calculateInterpolationPointsLastKeyframe(float interval) {
        sortKeyframes();
        validateKeyframes();

        regularlySampledValues.clear();

        for (auto it = keyframes.begin(); it != keyframes.end(); it++) {

            auto [lastTime, lastValue] = *(it - 1);
            auto [thisTime, thisValue] = *it;

            //TODO all deltaTime values have to be integer divisible by interval
            const auto deltaTime = thisTime - lastTime;
            const int numSubdivisions = static_cast<int>(deltaTime / interval);

            for (int i = 0; i < numSubdivisions; i++) {
                regularlySampledValues.push_back(lastValue);
            }
        }
    }

    void calculateInterpolationPointsLinear(float interval) {
        sortKeyframes();
        validateKeyframes();

        regularlySampledValues.clear();
        regularlySampledValues.push_back(keyframes.front().value);

        for (auto it = keyframes.begin() + 1; it != keyframes.end(); it++) {

            auto [lastTime, lastValue] = *(it - 1);
            auto [thisTime, thisValue] = *it;

            const auto deltaValue = thisValue - lastValue;

            //TODO all deltaTime values have to be integer divisible by interval
            const float deltaTime = thisTime - lastTime;
            const int numSubdivisions = static_cast<int>(deltaTime / interval);

            for (int i = 1; i < numSubdivisions; i++) {
                const float u = ((float) i) / ((float) numSubdivisions);
                const auto intermediateValue = lerp<ValueT>(lastValue, thisValue, u);
                regularlySampledValues.push_back(intermediateValue);
            }
            regularlySampledValues.push_back(thisValue);
        }
    }

    void calculateInterpolationPointsCubic(float interval) {
        throw std::runtime_error("not yet implemented");
    }
};

template<>
void Animator<glm::vec3>::printInterpolationPoints();

template<>
void Animator<glm::quat>::printInterpolationPoints();

/**
 * Abstract base class for all TargetAnimator template instantiations.
 * Makes it possible to refer to different template instantiates of TargetAnimator via pointer to this class.
 * For example, std::vector<TargetAnimatorBase*> can hold pointers to objects
 * of TargetAnimator<float>, TargetAnimator<glm::vec3>, TargetAnimator<glm::quat>, ..., etc.
 */
class TargetAnimatorBase {
public:
    virtual ~TargetAnimatorBase() = default;

    virtual bool apply(float time) = 0;
};

/**
 * Class template for writing the current value of an animator to some variable (target).
 * @tparam T type target value type
 */
template<typename T>
class TargetAnimator : public TargetAnimatorBase {
public:
    TargetAnimator(T &target, const Animator<T> &animator) :
            target(&target),
            animator(animator) {}

    ~TargetAnimator() override = default;

    /**
     * @return true if the animation has been applied to the target, else false
     */
    bool apply(float time) override {
        T oldValue = *target;
        T newValue = animator.getValue(time);
        *target = newValue;

        return isSignificantChange(newValue, oldValue);
    }

    template <typename T>
    bool isSignificantChange(const T &newValue, const T &oldValue) {
        if constexpr (std::is_same<T, glm::quat>::value) {
            return areQuatsFar(newValue, oldValue);
        } else if constexpr (std::is_same<T, glm::vec3>::value) {
            auto difference = glm::abs(newValue - oldValue);
            if (glm::length(difference) > 0.0001f) {
                return true;
            }
            return false;
        } else {
            return oldValue != newValue;
        }
    }

    /**
     * @param newQuat new quaternion value
     * @param oldQuat old quaternion value
     * @param threshold threshold that definess the quats closeness
     * @return true if the angle between quaternions larger than threshold,
     * otherwise false 
     */
    bool areQuatsFar(const glm::quat &newQuat, const glm::quat &oldQuat,
                             float threshold = 0.0001f) {
        float dotProduct = glm::dot(newQuat, oldQuat);
        dotProduct = glm::clamp(dotProduct, -1.0f, 1.0f);

        // Calculate the angle between the quaternions in radians
        float angle = 2.0f * acos(dotProduct);

        // Check if the angle is greater than the threshold
        return angle > threshold;
    }

private:
    T *target;
    Animator<T> animator;
};

void test_animator();