#include "app.h"

App::App(std::unique_ptr<Scene> scene, InputHandler *handler) {
    buildGlfwWindow(scene->width, scene->height);
    initTimer();
    graphicsEngine = std::make_unique<Engine>(window, std::move(scene));
    inputAdapter = GlfwInputAdapter(*window, *handler);
    inputAdapter.setup();
}

void App::buildGlfwWindow(int width, int height) {
    // initialize glfw
    glfwInit();

    // no default rendering client, we'll hook vulkan up to the window later
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    window = glfwCreateWindow(width, height, "Title", nullptr, nullptr);
    if (!window) {
        throw std::runtime_error("GLFW window creation failed!\n");
    }
}

void App::run() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        graphicsEngine->render();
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

void App::initTimer() {
    lastTime = glfwGetTime();
    currentTime = glfwGetTime();
    numFrames = 0;
    frameTime = 0;
}

App::~App() {
    glfwDestroyWindow(window);
    glfwTerminate();
}
