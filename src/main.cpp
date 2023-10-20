#include "app.h"

int main() {
    try {
        double aspectRatio {16.0 / 9.0};
        int imageWidth {1024};
        int imageHeight = static_cast<int>(imageWidth / aspectRatio);
        imageHeight = (imageHeight < 1) ? 1 : imageHeight;

        Scene *scene = new Scene(imageWidth, imageHeight);
        scene->initSimpleObjMeshScene();
        App *app = new App(scene);
        app->run();
        delete app;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}