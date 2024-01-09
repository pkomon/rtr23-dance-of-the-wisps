#include "default_input_handler.h"
#include "config.h"

void LogInputHandler::keyCallback(int key, int scancode, int action, int mods) {
    std::cout << "cursorKeyCallback" << std::endl; //TODO log event properties
}
void LogInputHandler::cursorPosCallback(double xPos, double yPos) {
    std::cout << "cursorPosCallback" << std::endl; //TODO log event properties
}
void LogInputHandler::cursorEnterCallback(int entered) {
    std::cout << "cursorEnterCallback" << std::endl; //TODO log event properties
}
void LogInputHandler::mouseButtonCallback(int button, int action, int mods) {
    std::cout << "mouseButtonCallback" << std::endl; //TODO log event properties
}
void LogInputHandler::scrollCallback(double xOffset, double yOffset) {
    std::cout << "scrollCallback" << std::endl; //TODO log event properties
}

DefaultInputHandler::DefaultInputHandler(Scene *scene): scene(scene) {}

void DefaultInputHandler::keyCallback(int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_LEFT_SHIFT) {
        isShiftPressed = action != GLFW_RELEASE;
    } else if (key == GLFW_KEY_LEFT_CONTROL) {
        isCtrlPressed = action != GLFW_RELEASE;
    } else if (key == GLFW_KEY_SPACE && action == GLFW_RELEASE) {
        isPaused = !isPaused;
        std::cout << "paused: " << isPaused << std::endl;

        if (isPaused) {
            scene->setUpdateEnabled(false);

            auto now = std::chrono::steady_clock::now();
            timeSinceAnimationStart = now - scene->startTime;
        } else {
            scene->setUpdateEnabled(true);

            auto now = std::chrono::steady_clock::now();
            scene->startTime = now - timeSinceAnimationStart;
        }
    } else if (key == GLFW_KEY_R && action == GLFW_RELEASE) {
        scene->startTime = std::chrono::high_resolution_clock::now();
    }
}

//TODO maybe move to utility header?
static glm::vec3 toSpherical(glm::vec3 center, glm::vec3 point) {
    auto diff = point - center;
    float radius = glm::length(diff);
    float theta = std::atan2(diff.z, diff.x);
    float phi = std::acos(diff.y / radius);
    return {radius, phi, theta};
}

// TODO maybe move to utility header?
static glm::vec3 toCartesian(glm::vec3 center, float radius, float phi, float theta) {
    return center + glm::vec3(
        radius * std::sin(phi) * std::cos(theta),
        radius * std::cos(phi),
        radius * std::sin(phi) * std::sin(theta)
    );
}

void DefaultInputHandler::cursorPosCallback(double xPos, double yPos) {
    if (isLeftMousePressed) {
        const auto xDiff = static_cast<float>(xPosLast - xPos);
        const auto yDiff = static_cast<float>(yPosLast - yPos);

        auto& camera = scene->getCamera();

        if (isShiftPressed) {
            auto move = DRAG_SENSITIVITY * glm::vec3(xDiff, -yDiff, 0);
            camera.transform.translateLocal(move);
            rotationCenter += camera.transform.transformDirection(move);
        } else {
            // transform to spherical, apply rotation, transform back to cartesian
            // there are probably faster ways of doing this, but good enough for now
            auto spherical = toSpherical(rotationCenter, camera.transform.translation);
            //std::cout << "r=" << spherical.x << ", phi=" << spherical.y << ", theta=" << spherical.z << std::endl;
            spherical.y += yDiff * ORBIT_SENSITIVITY;
            spherical.z -= xDiff * ORBIT_SENSITIVITY;
            auto cartesian = toCartesian(rotationCenter, spherical.x, spherical.y, spherical.z);
            //std::cout << "x=" << spherical.x << ", y=" << spherical.y << ", z=" << spherical.z << std::endl;
            camera.transform.translation = cartesian;
            camera.transform.lookAt(rotationCenter);
        }

        updateCamera();
    }
    xPosLast = xPos;
    yPosLast = yPos;
}

void DefaultInputHandler::mouseButtonCallback(int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        isLeftMousePressed = action == GLFW_PRESS;
    }
}

// adjust orbit radius by scrolling
// adjust focus distance by scrolling + left shift
// adjust defocus angle by scrolling + left ctrl
void DefaultInputHandler::scrollCallback(double xOffset, double yOffset) {
    float sign = (yOffset > 0) ? 1.0f : -1.0f;
    auto& camera = scene->getCamera();
    if (isShiftPressed) {
        camera.focusDistance = std::max(1.0f, camera.focusDistance + SCROLL_SENSITIVITY * sign);
        std::cout << "focus distance: " << camera.focusDistance << std::endl;
    } else if (isCtrlPressed) {
        camera.defocusAngle = std::max(0.0f, camera.defocusAngle + DEFOCUS_ANGLE_SENSITIVITY * sign);
        std::cout << "defocus angle: " << camera.defocusAngle << std::endl;
    } else {
        auto spherical = toSpherical(rotationCenter, camera.transform.translation);
        spherical.x = std::max(1.0f, spherical.x + SCROLL_SENSITIVITY * sign);
        std::cout << "radius: " << spherical.x << std::endl;
        auto cartesian = toCartesian(rotationCenter, spherical.x, spherical.y, spherical.z);
        camera.transform.translation = cartesian;
    }
    updateCamera();

}

void DefaultInputHandler::updateCamera() {
    auto& camera = scene->getCamera();
    camera.updateDynamicSceneData();
}
