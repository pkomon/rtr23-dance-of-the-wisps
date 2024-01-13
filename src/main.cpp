#include "app.h"
#include "default_input_handler.h"
#include "gltf_scene_loader.h"
#include "hardcoded_scenes.h"
#include "run_config.h"
#include "animator.h"

int main(int argc, char* argv[]) {
    try {
        Config config = getDefaultConfig();

        if (argc == 2) {
            // path was passed
            std::cout << "Reading config from path \"" << argv[1] << "\"" << std::endl;
            config = readConfigFromFile(std::filesystem::path(argv[1]));
        } else {
            std::cout << "No path supplied, use default config." << std::endl;
        }

        printConfig(config);

        std::unique_ptr<Scene> scene;
        if (config.sceneFilePath.empty()) {
            std::cout << "No scene file specified in config. Using hardcoded scene." << std::endl;
            scene = std::move(createCornellBoxScene(-1, -1));
            //addCameraAnimation(*scene);
            //addObjectAnimationForHardcodedScene(*scene);
        } else {
            std::cout << "Scene file specified in config. Loading scene file." << std::endl;
            GltfSceneLoader loader;
            scene = std::move(loader.loadFromFile(config.sceneFilePath));
        }

        applyConfigToScene(config, *scene);

        auto inputHandler = std::make_unique<DefaultInputHandler>(scene.get());
        auto app = std::make_unique<App>(std::move(scene), inputHandler.get(),
                                         config.isFullScreen);
        app->run();
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}