#include "app.h"
#include "default_input_handler.h"
#include "scene_loader.h"

int main() {
    try {
        double aspectRatio {16.0 / 9.0};
        int imageWidth {1920};
        int imageHeight = static_cast<int>(imageWidth / aspectRatio);
        imageHeight = (imageHeight < 1) ? 1 : imageHeight;

        // std::unique_ptr<SceneLoader> loader = std::make_unique<GltfSceneLoader>();
        // Scene* scene = loader->loadFromFile("models/cornell_box/cornell_box_scene.glb");

        Scene *scene = new Scene(imageWidth, imageHeight);
        scene->initCornellBoxScene();
        // scene->initSimpleObjMeshScene();

        auto inputHandler = std::make_unique<DefaultInputHandler>(scene);
        App *app = new App(scene, inputHandler.get());
        app->run();
        delete app;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}