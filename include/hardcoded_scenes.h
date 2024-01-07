#pragma once

#include "scene.h"

std::unique_ptr<Scene> createCornellBoxScene(int width, int height);

std::unique_ptr<Scene> createCornellBoxSceneWithCameraAnimation(int width, int height);

std::unique_ptr<Scene> createCornellBoxSceneWithObjectAnimation(int width, int height);