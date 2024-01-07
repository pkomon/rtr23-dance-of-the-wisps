#pragma once

#include "scene.h"

std::unique_ptr<Scene> createCornellBoxScene(int width, int height);

std::unique_ptr<Scene> createCornellBoxSceneWithAnimation(int width, int height);