#include "app.h"

int main() {
    try {
        App *app = new App(1024, 1024);
        app->run();
        delete app;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }

    return 0;
}