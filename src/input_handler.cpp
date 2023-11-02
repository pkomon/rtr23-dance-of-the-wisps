#include "config.h"
#include "input_handler.h"

// empty implementations for convenience
void InputHandler::keyCallback(int key, int scancode, int action, int mods) {}
void InputHandler::cursorPosCallback(double xPos, double yPos) {}
void InputHandler::cursorEnterCallback(int entered) {}
void InputHandler::mouseButtonCallback(int button, int action, int mods) {}
void InputHandler::scrollCallback(double xOffset, double yOffset) {}

void GlfwInputAdapter::glfwKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    auto inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->keyCallback(key, scancode, action, mods);
}

void GlfwInputAdapter::glfwCursorPosCallback(GLFWwindow *window, double xPos, double yPos) {
    auto inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->cursorPosCallback(xPos, yPos);
}

void GlfwInputAdapter::glfwCursorEnterCallback(GLFWwindow *window, int entered) {
    auto inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->cursorEnterCallback(entered);
}

void GlfwInputAdapter::glfwMouseButtonCallback(GLFWwindow *window, int button, int action, int mods) {
    auto inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->mouseButtonCallback(button, action, mods);
}

void GlfwInputAdapter::glfwScrollCallback(GLFWwindow *window, double xOffset, double yOffset) {
    auto inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->scrollCallback(xOffset, yOffset);
}

GlfwInputAdapter::GlfwInputAdapter(GLFWwindow& window, InputHandler& inputHandler):
    window(&window),
    inputHandler(&inputHandler)
{}

void GlfwInputAdapter::setup() {
    glfwSetWindowUserPointer(window, inputHandler);
    glfwSetKeyCallback(window, glfwKeyCallback);
    glfwSetCursorPosCallback(window, glfwCursorPosCallback);
    glfwSetCursorEnterCallback(window, glfwCursorEnterCallback);
    glfwSetMouseButtonCallback(window, glfwMouseButtonCallback);
    glfwSetScrollCallback(window, glfwScrollCallback);
}
