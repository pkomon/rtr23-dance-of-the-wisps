#pragma once

#include "config.h"
#include "scene.h"

class InputHandler {
public:
    virtual void keyCallback(int key, int scancode, int action, int mods);
    virtual void cursorPosCallback(double xPos, double yPos);
    virtual void cursorEnterCallback(int entered);
    virtual void mouseButtonCallback(int button, int action, int mods);
    virtual void scrollCallback(double xOffset, double yOffset);

private:
    bool mouseIsPressed;
};

// Sets up callback functions for the GLFW window to call member functions of InputHandler object.
// TODO could provide more general version
//  enables writing implementations for different input APIs (e.g. GLFW, SDL, native, ...).
//  requires more general InputHandler callback signatures
class GlfwInputAdapter {
public:
    GlfwInputAdapter() = default;
    GlfwInputAdapter(GLFWwindow& window, InputHandler& handler);

    void setup();

    static void glfwKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);

    static void glfwCursorPosCallback(GLFWwindow *window, double xPos, double yPos);

    static void glfwCursorEnterCallback(GLFWwindow *window, int entered);

    static void glfwMouseButtonCallback(GLFWwindow *window, int button, int action, int mods);

    static void glfwScrollCallback(GLFWwindow *window, double xOffset, double yOffset);

private:
    GLFWwindow* window = nullptr;
    InputHandler* inputHandler = nullptr;
};
