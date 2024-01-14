#pragma once

#include "json.hpp"
#include "scene.h"

using json = nlohmann::json;

FilterType filterTypeFromString(const std::string &filterTypeString);

struct Config {
    int width;
    int height;
    int samplesPerPixel;
    int maxRayBounces;
    std::string sceneFilePath;
    FilterType filterType;
    /** Default set to true, due to Submission 4 */
    bool isFullScreen = true;
    bool isMusicEnabled = false;
    std::string musicFilePath;
};

/**
 * Implementation of json -> Config conversion
 * @param jsonObject input json
 * @param config output config
 */
void from_json(const json &jsonObject, Config &config);

Config getDefaultConfig();

Config readConfigFromFile(const std::filesystem::path& path);

void printConfig(const Config &config);

void applyConfigToScene(const Config& config, Scene& scene);