#include "app.h"
#include "default_input_handler.h"

int main() {
    try {
        double aspectRatio {1.0 / 1.0};
        int imageWidth {800};
        int imageHeight = static_cast<int>(imageWidth / aspectRatio);
        imageHeight = (imageHeight < 1) ? 1 : imageHeight;

        Scene *scene = new Scene(imageWidth, imageHeight);
        scene->initCornellBoxScene();

        auto inputHandler = std::make_unique<DefaultInputHandler>(scene);
        App *app = new App(scene, inputHandler.get());
        app->run();
        delete app;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}