#pragma once

#include "config.h"
#include "engine.h"
#include "scene.h"

class App {
private:
    Engine *graphicsEngine;
    GLFWwindow *window;
    Scene *scene;

    double lastTime, currentTime;
    int numFrames;
    float frameTime;

    void buildGlfwWindow(int width, int height);
    void calculateFrameRate();
    void initTimer();

public:
    App(int width, int height);
    ~App();
    void run();
};