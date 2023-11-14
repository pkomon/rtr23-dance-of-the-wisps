#include "scene_loader.h"

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE         /* do not use std_image_write.h but define tinygltf::WriteImageData */
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE /* do not try to include std_image_write.h */
#define TINYGLTF_NO_EXTERNAL_IMAGE          /* turn off loading image from external files */
#define TINYGLTF_USE_CPP14                  /* enable cpp14 features */

#include "tiny_gltf.h"

#include <cassert>
#include "glm/gtc/quaternion.hpp"

/**
 * Since we are not using stb_image_write, tinygltf requires us to implement this function for image writing.
 * We never want to write anything, so just throw an exception.
 */
bool tinygltf::WriteImageData(const std::string *basepath, const std::string *filename,
                    const Image *image, bool embedImages,
                    const URICallbacks *uri_cb, std::string *out_uri, void *){
    throw std::runtime_error("not implemented");
}

static void ensureAccessorTypes(const tinygltf::Accessor& accessor, int type, int componentType) {
    assert(accessor.type == type);
    assert(accessor.componentType == componentType);
}

template<typename ReturnAsT, typename ReadAsT = ReturnAsT>
static std::vector<ReturnAsT> accessorToVector(const tinygltf::Accessor& accessor, const tinygltf::Model& model) {
    const auto &bufferView = model.bufferViews[accessor.bufferView];
    const auto &buffer = model.buffers[bufferView.buffer];

    auto dataStart = buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;
    size_t addressIncrement = bufferView.byteStride == 0 ? sizeof(ReadAsT) : bufferView.byteStride;

    std::vector<ReturnAsT> result(accessor.count);
    for (size_t elementIndex = 0; elementIndex < accessor.count; ++elementIndex) {
        result[elementIndex] = static_cast<ReturnAsT>(*(reinterpret_cast<const ReadAsT *>(dataStart + elementIndex * addressIncrement)));
    }

    return result;
}

Scene* GltfSceneLoader::loadFromFile(const std::filesystem::path &path) {
    auto model = loadGltfModel(path);

    // only use first scene for now
    auto gltfScene = model.scenes[0];


    auto* scene = new Scene(512, 512); //TODO width, height

    std::map<size_t, size_t> gltfMeshIndexToSceneMeshIndex;
    for (size_t modelMeshIndex = 0; modelMeshIndex < model.meshes.size(); ++modelMeshIndex) {
        const auto& mesh = model.meshes[modelMeshIndex];
        const auto sceneMeshIndex = scene->addMesh(createMesh(mesh, model));
        gltfMeshIndexToSceneMeshIndex[modelMeshIndex] = sceneMeshIndex;
    }

    bool foundCamera = false;
    Camera camera;
    for (auto gltfNodeIndex: gltfScene.nodes) {
        const auto& node = model.nodes[gltfNodeIndex];

        if (node.camera != -1) {
            if (foundCamera) {
                std::cout << "\tWarning: Found more then one camera in this scene. Using first one." << std::endl;
                continue;
            }
            // this node is a camera
            camera = getCameraFromNode(node, model.cameras[node.camera]);
            std::cout << "\tFound camera in gltf scene." << std::endl;
            foundCamera = true;
            continue;
        }

        if (!node.children.empty()) {
            // this node has children
            //TODO maybe take hierarchy into account in the future
            std::cout << "\tWarning: Found node with children. Not added to scene." << std::endl;
            continue;
        }

        int sceneMeshIndex = gltfMeshIndexToSceneMeshIndex[node.mesh];
        auto transform = getTransformFromNodeAsMat4(node);

        scene->objects.emplace_back(sceneMeshIndex, 0, transform);
    }

    if (!foundCamera) {
        throw std::runtime_error("Scene did not have camera node");
    }

    //TODO load materials as well
    scene->materials.emplace_back(MaterialType::DIFFUSE, glm::vec3(0.5f), glm::vec4(0.0f));
    scene->materials.emplace_back(MaterialType::EMITTER, glm::vec3(40.0f), glm::vec4(0.0f));

    //TODO remove, debugging with untitled scene
    scene->objects[1].materialId = 1;

    scene->initScene();

    scene->sceneData = {};
    scene->startTime = std::chrono::high_resolution_clock::now();
    scene->sceneData.time = 0.0f;
    scene->sceneData.spp = 4;
    scene->sceneData.maxRayBounces = 3;
    scene->sceneData.triangleCount = scene->triangles.size();

    scene->setCamera(camera);
    scene->getCamera().update();

    return scene;
}

tinygltf::Model GltfSceneLoader::loadGltfModel(const std::filesystem::path &path) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;

    std::string error;
    std::string warning;

    std::cout << "Loading scene from " << path << std::endl;

    bool success = loader.LoadBinaryFromFile(&model, &error, &warning, path.string());

    if (!success) {
        throw std::runtime_error("\tfailed to load file " + path.string() + ": " + error);
    }

    if (!warning.empty()) {
        std::cout << "\twarning: " << warning << std::endl;
    }

    logModelStats(model);

    return model;
}

glm::mat4 GltfSceneLoader::getTransformFromNodeAsMat4(const tinygltf::Node &node) {
    auto transform = glm::mat4(1.0f);

    if (!node.translation.empty()) {
        transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
    }

    if (!node.rotation.empty()) {
        auto quat = glm::quat(node.rotation[0], node.rotation[1], node.rotation[2], node.rotation[3]);
        transform = transform * glm::mat4_cast(quat);
    }

    if (!node.scale.empty()) {
        transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
    }

    return transform;
}

Camera GltfSceneLoader::getCameraFromNode(const tinygltf::Node &node, const tinygltf::Camera &gltfCamera) {
    if (gltfCamera.type != "perspective") {
        throw std::runtime_error("non-perspective camera in scene");
    }

    auto camera = Camera();
    auto transform = getTransformFromNodeAsMat4(node);
    camera.position = glm::vec3(transform * glm::vec4(0, 0, 0, 1));
    camera.lookAt = glm::vec3(transform * glm::vec4(0, 0, -1, 1));
    camera.verticalFov = glm::degrees(static_cast<float>(gltfCamera.perspective.yfov));

    if (gltfCamera.extras.Has("defocusAngle")) {
        camera.defocusAngle = static_cast<float>(gltfCamera.extras.Get("defocusAngle").GetNumberAsDouble());
    }
    if (gltfCamera.extras.Has("focusDistance")) {
        camera.focusDistance = static_cast<float>(gltfCamera.extras.Get("focusDistance").GetNumberAsDouble());
    }

    //TODO width and height should be set based on window size
    camera.width = 512;
    camera.height = 512;

    return camera;
}

std::shared_ptr<AbstractMesh> GltfSceneLoader::createMesh(const tinygltf::Mesh& mesh, const tinygltf::Model& model) {
    if (mesh.primitives.size() > 1) {
        std::cout << "warning: primitive had more than one element" << std::endl;
    }

    const tinygltf::Primitive& primitive = mesh.primitives[0];

    if (!primitive.attributes.contains("POSITION")) {
        std::cout << "warning: mesh did not contain positions" << std::endl;
    }

    if (!primitive.attributes.contains("NORMAL")) {
        std::cout << "warning: mesh did not contain normals" << std::endl;
    }

    const auto& indicesAccessor = model.accessors[primitive.indices];
    const auto& positionsAccessor = model.accessors[primitive.attributes.at("POSITION")];
    const auto& normalsAccessor = model.accessors[primitive.attributes.at("NORMAL")];

    //TODO what if types don't match exactly but are compatible?
    ensureAccessorTypes(indicesAccessor, TINYGLTF_TYPE_SCALAR, TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT);
    ensureAccessorTypes(positionsAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);
    ensureAccessorTypes(normalsAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);

    std::vector<std::size_t> indices = accessorToVector<std::size_t, unsigned short>(indicesAccessor, model);
    std::vector<glm::vec3> positions = accessorToVector<glm::vec3>(positionsAccessor, model);
    std::vector<glm::vec3> normals = accessorToVector<glm::vec3>(normalsAccessor, model);
    auto uvs = std::vector<Mesh::Uv>();

    return std::make_shared<Mesh>(positions, normals, uvs, indices);
}

void GltfSceneLoader::logModelStats(const tinygltf::Model &model) {
    std::cout << "# scenes: " << model.scenes.size() << std::endl
        << "# nodes: " << model.nodes.size() << std::endl
        << "# cameras: " << model.cameras.size() << std::endl
        << "# meshes: " << model.meshes.size() << std::endl
        << "# materials: " << model.materials.size() << std::endl;
    //TODO maybe include other things as well, mainly used for debugging for now
}
