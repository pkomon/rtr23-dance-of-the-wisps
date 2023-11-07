#include "scene_loader.h"

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE         /* do not use std_image_write.h but define tinygltf::WriteImageData */
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE /* do not try to include std_image_write.h */
#define TINYGLTF_NO_EXTERNAL_IMAGE          /* turn off loading image from external files */
#define TINYGLTF_USE_CPP14                  /* enable cpp14 features */

#include "tiny_gltf.h"

/**
 * Since we are not using stb_image_write, tinygltf requires us to implement this function for image writing.
 * We never want to write anything, so just throw an exception.
 */
bool tinygltf::WriteImageData(const std::string *basepath, const std::string *filename,
                    const Image *image, bool embedImages,
                    const URICallbacks *uri_cb, std::string *out_uri, void *){
    throw std::runtime_error("not implemented");
}

Scene GltfSceneLoader::loadFromFile(const std::filesystem::path &path) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;

    std::string error;
    std::string warning;

    std::cout << "Loading scene from " << path << std::endl;

    bool success = loader.LoadBinaryFromFile(&model, &error, &warning, path.string());

    if (!success) {
        throw std::runtime_error("failed to load file " + path.string() + ": " + error);
    }

    if (!warning.empty()) {
        std::cout << "\twarning: " << warning << std::endl;
    }

    //TODO implement actual loading here
    logModelStats(model);

    return Scene(0, 0);
}

void GltfSceneLoader::logModelStats(const tinygltf::Model &model) {
    std::cout << "# scenes: " << model.scenes.size() << std::endl
        << "# nodes: " << model.nodes.size() << std::endl
        << "# cameras: " << model.cameras.size() << std::endl
        << "# meshes: " << model.meshes.size() << std::endl
        << "# materials: " << model.materials.size() << std::endl;
    //TODO maybe include other things as well, mainly used for debugging for now
}
