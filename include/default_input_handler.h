#include "input_handler.h"

class DefaultInputHandler : public InputHandler {
public:
    DefaultInputHandler(Scene* scene);

    void keyCallback(int key, int scancode, int action, int mods) override;
    void cursorPosCallback(double xPos, double yPos) override;
    void mouseButtonCallback(int button, int action, int mods) override;

private:
    const float ORBIT_SENSITIVITY = 0.01f;
    const float DRAG_SENSITIVITY = 0.05f;

    Scene* scene;
    bool isMousePressed = false;
    bool isOrbit = true;
    double xPosLast;
    double yPosLast;
};
