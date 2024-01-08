#include "app.h"
#include "default_input_handler.h"
#include "gltf_scene_loader.h"
#include "hardcoded_scenes.h"

#include "animator.h"
int main() {
    try {
        double aspectRatio {16.0 / 9.0};
        int imageWidth {1920};
        int imageHeight = static_cast<int>(imageWidth / aspectRatio);
        imageHeight = (imageHeight < 1) ? 1 : imageHeight;

        GltfSceneLoader loader;
        loader.width = imageWidth;
        loader.height = imageHeight;
        //std::unique_ptr<Scene> scene = loader.loadFromFile("models/cornell_box/cornell_box_scene.glb");
        //std::unique_ptr<Scene> scene = loader.loadFromFile("models/cornell_box/cornell_box_scene_no_transforms.glb");
        std::unique_ptr<Scene> scene = loader.loadFromFile("models/cornell_box/cornell_box_scene_no_transforms_animated.glb");


        //std::unique_ptr<Scene> scene = createCornellBoxScene(imageWidth, imageHeight);
        //addCameraAnimation(*scene);
        //addObjectAnimationForHardcodedScene(*scene);

        auto inputHandler = std::make_unique<DefaultInputHandler>(scene.get());
        auto app = std::make_unique<App>(std::move(scene), inputHandler.get());
        app->run();
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}