#include "run_config.h"

#include <fstream>
#include "json.hpp"

using json = nlohmann::json;

FilterType filterTypeFromString(const std::string &filterTypeString) {
    if (filterTypeString == "Gaussian") {
        return FilterType::GAUSSIAN;
    } else if (filterTypeString == "Median") {
        return FilterType::MEDIAN;
    } else if (filterTypeString == "Adaptive Median") {
        return FilterType::ADAPTIVE_MEDIAN;
    } else if (filterTypeString == "Mitchell Netravali") {
        return FilterType::MITCHELL_NETRAVALI;
    }
    return FilterType::UNDEFINED;
}

void from_json(const json &j, Config &config) {
    j.at("width").get_to(config.width);
    j.at("height").get_to(config.height);
    j.at("samplesPerPixel").get_to(config.samplesPerPixel);
    j.at("maxRayBounces").get_to(config.maxRayBounces);
    j.at("sceneFilePath").get_to(config.sceneFilePath);
    j.at("isFullScreen").get_to(config.isFullScreen);
    j.at("isMusicEnabled").get_to(config.isMusicEnabled);
    j.at("musicFilePath").get_to(config.musicFilePath);

    std::string filterTypeString;
    j.at("filterType").get_to(filterTypeString);
    config.filterType = filterTypeFromString(filterTypeString);
}

Config getDefaultConfig() {
    double aspectRatio {16.0 / 9.0};
    int imageWidth {1920};
    int imageHeight = static_cast<int>(imageWidth / aspectRatio);
    imageHeight = (imageHeight < 1) ? 1 : imageHeight;

    Config config;
    config.width = imageWidth;
    config.height = imageHeight;
    config.samplesPerPixel = 1;
    config.maxRayBounces = 3;
    config.sceneFilePath = "models/possible_final_scene/possible_final_scene.glb";
    config.filterType = FilterType::GAUSSIAN;
    config.musicFilePath = "models/possible_final_scene/khruangbin-binbin-secretTrack.wav";
    config.isFullScreen = true;
    config.isMusicEnabled = true;
    return config;
}

Config readConfigFromFile(const std::filesystem::path& path) {

    std::ifstream inputStream(path);
    if (!inputStream.is_open()) {
        throw std::runtime_error("Failed reading config file at \"" + path.string() + "\":  Could not open file");
    }

    json data = json::parse(inputStream);
    Config config = data.get<Config>(); // uses from_json(const json&, Config&)
    return config;
}

void printConfig(const Config &config) {
    std::cout << "Config:"
            << "\n\twidth: " << config.width
            << "\n\theight: " << config.height
            << "\n\tsamples per pixel: " << config.samplesPerPixel
            << "\n\tmax ray bounces: " << config.maxRayBounces
            << "\n\tfilter type: " << static_cast<int>(config.filterType)
            << "\n\tscene file path: " << config.sceneFilePath
            << "\n\tfull screen: " << config.isFullScreen
            << "\n\tmusic enabled: " << config.isMusicEnabled
            << "\n\tmusic file path: " << config.musicFilePath
            << std::endl;
}

void applyConfigToScene(const Config& config, Scene& scene) {
    scene.width = config.width;
    scene.height = config.height;

    Camera& camera = scene.getCamera();
    camera.width = config.width;
    camera.height = config.height;
    camera.updateDynamicSceneData();

    DynamicSceneData& dynamicSceneData = scene.getDynamicSceneData();
    dynamicSceneData.maxRayBounces = config.maxRayBounces;
    dynamicSceneData.sqrtSpp = config.samplesPerPixel;
    dynamicSceneData.filterType = static_cast<std::underlying_type_t<FilterType>>(config.filterType);
}
