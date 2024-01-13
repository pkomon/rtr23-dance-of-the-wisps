#pragma once

#include "config.h"
#include "engine.h"
#include "scene.h"
#include "input_handler.h"

class App {
private:
    std::unique_ptr<Engine> graphicsEngine;
    GLFWwindow *window;
    GlfwInputAdapter inputAdapter;

    double lastTime, currentTime;
    int numFrames;
    float frameTime;

    void buildGlfwWindow(int width, int height, const bool isFullScreen);
    void calculateFrameRate();
    void initTimer();

public:
    App(std::unique_ptr<Scene> scene, InputHandler *handler,
        const bool isFullScreen);
    ~App();
    void run();
};