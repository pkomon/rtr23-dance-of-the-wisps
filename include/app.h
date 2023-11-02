#pragma once

#include "config.h"
#include "engine.h"
#include "scene.h"
#include "input_handler.h"

class App {
private:
    Engine *graphicsEngine;
    GLFWwindow *window;
    GlfwInputAdapter inputAdapter;

    double lastTime, currentTime;
    int numFrames;
    float frameTime;

    void buildGlfwWindow(int width, int height);
    void calculateFrameRate();
    void initTimer();

public:
    App(Scene* scene, InputHandler* handler);
    ~App();
    void run();
};