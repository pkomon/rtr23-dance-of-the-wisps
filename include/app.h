#pragma once

#include "config.h"
#include "engine.h"
#include "scene.h"

class App {
private:
    Engine *graphicsEngine;
    GLFWwindow *window;

    double lastTime, currentTime;
    int numFrames;
    float frameTime;

    void buildGlfwWindow(int width, int height);
    void calculateFrameRate();
    void initTimer();

public:
    App(Scene* scene);
    ~App();
    void run();
};