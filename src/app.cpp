#include "app.h"

App::App(int width, int height) {
    build_glfw_window(width, height);

    graphicsEngine = new Engine(width, height, window);

    scene = new Scene();
}

void App::build_glfw_window(int width, int height) {
    // initialize glfw
    glfwInit();

    // no default rendering client, we'll hook vulkan up to the window later
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    if (window = glfwCreateWindow(width, height, "Title", nullptr, nullptr)) {
    } else {
        throw std::runtime_error("GLFW window creation failed!\n");
    }
}

void App::run() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        graphicsEngine->render(scene);
        calculateFrameRate();
    }
}

void App::calculateFrameRate() {
    currentTime = glfwGetTime();
    double delta = currentTime - lastTime;

    if (delta >= 1) {
        int framerate{std::max(1, int(numFrames / delta))};
        std::stringstream title;
        title << "Running at " << framerate << " fps.";
        glfwSetWindowTitle(window, title.str().c_str());
        lastTime = currentTime;
        numFrames = -1;
        frameTime = float(1000.0 / framerate);
    }

    ++numFrames;
}

App::~App() {
    delete graphicsEngine;
    delete scene;
}