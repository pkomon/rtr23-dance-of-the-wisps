#pragma once

#include <vulkan/vulkan.hpp>
#include <glfw/glfw3.h>
#include <iostream>
#include <vector>
#include <set>
#include <string>
#include <optional>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <math.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include <thread>
#include <mutex>

# define M_PI 3.14159265358979323846  /* pi */

enum class PipelineTypes {
    RAYTRACE,
};

enum class MaterialType { DIFFUSE, METAL, DIELECTRIC };

std::vector<std::string> split(std::string line, std::string delimiter);
float Deg2Rad(float theta);