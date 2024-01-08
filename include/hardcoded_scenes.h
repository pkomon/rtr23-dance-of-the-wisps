#pragma once

#include "scene.h"

std::unique_ptr<Scene> createCornellBoxScene(int width, int height);

void addCameraAnimation(Scene &scene);

void addObjectAnimationForHardcodedScene(Scene &scene);