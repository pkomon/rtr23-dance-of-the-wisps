#include "input_handler.h"

class LogInputHandler : public InputHandler {
    void keyCallback(int key, int scancode, int action, int mods) override;
    void cursorPosCallback(double xPos, double yPos) override;
    void cursorEnterCallback(int entered) override;
    void mouseButtonCallback(int button, int action, int mods) override;
    void scrollCallback(double xOffset, double yOffset) override;
};

// TODO find better name
class DefaultInputHandler : public InputHandler {
public:
    DefaultInputHandler(Scene *scene);

    void keyCallback(int key, int scancode, int action, int mods) override;

    void cursorPosCallback(double xPos, double yPos) override;

    void mouseButtonCallback(int button, int action, int mods) override;

    void scrollCallback(double xOffset, double yOffset) override;

private:
    const float ORBIT_SENSITIVITY = 0.01f;
    const float DRAG_SENSITIVITY = 0.05f;
    const float SCROLL_SENSITIVITY = 2.0f;
    const float DEFOCUS_ANGLE_SENSITIVITY = 2.0f;

    void updateCamera();

    Scene *scene;
    bool isLeftMousePressed = false;
    bool isShiftPressed = false;
    bool isCtrlPressed = false;
    double xPosLast;
    double yPosLast;
    glm::vec3 rotationCenter = glm::vec3(0.0f);

    bool isPaused = false;
    std::chrono::steady_clock::duration timeSinceAnimationStart;
};
