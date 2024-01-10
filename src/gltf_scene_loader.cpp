#include "gltf_scene_loader.h"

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
                              const URICallbacks *uri_cb, std::string *out_uri, void *) {
    throw std::runtime_error("not implemented");
}

static void ensureAccessorTypes(const tinygltf::Accessor &accessor, int type, int componentType) {
    assert(accessor.type == type);
    assert(accessor.componentType == componentType);
}

template<typename ReturnAsT, typename ReadAsT = ReturnAsT>
static std::vector<ReturnAsT> accessorToVector(const tinygltf::Accessor &accessor, const tinygltf::Model &model) {
    const auto &bufferView = model.bufferViews[accessor.bufferView];
    const auto &buffer = model.buffers[bufferView.buffer];

    auto dataStart = buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;
    size_t addressIncrement = bufferView.byteStride == 0 ? sizeof(ReadAsT) : bufferView.byteStride;

    std::vector<ReturnAsT> result(accessor.count);
    for (size_t elementIndex = 0; elementIndex < accessor.count; ++elementIndex) {
        const auto address = dataStart + elementIndex * addressIncrement;
        result[elementIndex] = static_cast<ReturnAsT>(*(reinterpret_cast<const ReadAsT *>(address)));
    }

    return result;
}

std::unique_ptr<Scene> GltfSceneLoader::loadFromFile(const std::filesystem::path &path) {
    auto gltfModel = loadGltfModel(path);

    // only use first scene for now
    const auto &gltfScene = gltfModel.scenes[0];

    auto scene = std::make_unique<Scene>(-1, -1); //TODO width, height

    std::map<size_t, size_t> gltfMeshIndexToSceneMeshIndex;
    for (size_t gltfMeshIndex = 0; gltfMeshIndex < gltfModel.meshes.size(); ++gltfMeshIndex) {
        const auto &gltfMesh = gltfModel.meshes[gltfMeshIndex];
        const auto mesh = createMeshFromGltfMesh(gltfMesh, gltfModel);
        const auto sceneMeshIndex = scene->addMesh(mesh);
        gltfMeshIndexToSceneMeshIndex[gltfMeshIndex] = sceneMeshIndex;
    }

    std::map<size_t, TextureId> gltfTextureIndexToSceneTextureIndex;
    for (std::size_t gltfTextureIndex = 0; gltfTextureIndex < gltfModel.textures.size(); ++gltfTextureIndex) {
        const auto &gltfTexture = gltfModel.textures[gltfTextureIndex];
        auto textureData = getTextureDataFromGltfTexture(gltfTexture, gltfModel);
        const auto sceneTextureIndex = scene->addTexture(std::move(textureData));
        gltfTextureIndexToSceneTextureIndex[gltfTextureIndex] = sceneTextureIndex;
    }

    std::map<size_t, size_t> gltfMaterialIndexToSceneMaterialIndex;
    for (size_t gltfMaterialIndex = 0; gltfMaterialIndex < gltfModel.materials.size(); ++gltfMaterialIndex) {
        const auto &gltfMaterial = gltfModel.materials[gltfMaterialIndex];
        const auto material = getMaterialFromGltfMaterial(gltfMaterial, gltfTextureIndexToSceneTextureIndex);
        const auto sceneMaterialIndex = scene->addMaterial(material);
        gltfMaterialIndexToSceneMaterialIndex[gltfMaterialIndex] = sceneMaterialIndex;
    }

    bool foundCamera = false;
    Camera camera;
    int gltfCameraNodeIndex = -1;
    std::map<size_t, GraphicsObjectId> gltfNodeIndexToGraphicsObjectId;
    for (auto gltfNodeIndex: gltfScene.nodes) {
        const auto &node = gltfModel.nodes[gltfNodeIndex];
        std::cout << "Loading node \"" << node.name << "\"" << std::endl;

        if (node.camera != -1) {
            if (foundCamera) {
                std::cout << "\tWarning: Found more then one camera in this scene. Using first one." << std::endl;
                continue;
            }
            // this node is a camera
            camera = getCameraFromGltfNode(node, gltfModel.cameras[node.camera]);
            camera.width = -1;
            camera.height = -1;
            std::cout << "\tFound camera in gltf scene." << std::endl;
            foundCamera = true;
            gltfCameraNodeIndex = gltfNodeIndex;
            continue;
        } else if (node.mesh == -1) {
            std::cout << "\tWarning: Found node without mesh. Skipping." << std::endl;
            continue;
        }

        if (!node.children.empty()) {
            // this node has children
            //TODO maybe take hierarchy into account in the future
            std::cout << "\tWarning: Found node with children. Not added to scene." << std::endl;
            continue;
        }

        int sceneMeshIndex = gltfMeshIndexToSceneMeshIndex[node.mesh];
        auto transform = getTransformFromGltfNodeAsTransform(node);

        // we apply materials per node, so use material of first mesh primitive of this node's mesh
        int gltfMaterialIndex = gltfModel.meshes[sceneMeshIndex].primitives[0].material;
        auto sceneMaterialIndex = gltfMaterialIndexToSceneMaterialIndex[gltfMaterialIndex];

        const GraphicsObjectId graphicsObjectId = scene->addGraphicsObject(
                GraphicsObject(sceneMeshIndex, sceneMaterialIndex, transform));
        gltfNodeIndexToGraphicsObjectId[gltfNodeIndex] = graphicsObjectId;
    }

    if (!foundCamera) {
        throw std::runtime_error("Scene did not have camera node");
    }

    scene->setCamera(camera);

    for (int gltfAnimationIndex = 0; gltfAnimationIndex < gltfModel.animations.size(); ++gltfAnimationIndex) {
        const auto &gltfAnimation = gltfModel.animations[gltfAnimationIndex];
        std::cout << "Loading animation \"" << gltfAnimation.name << "\"" << std::endl;

        for (const auto &gltfAnimationChannel: gltfAnimation.channels) {
            std::unique_ptr<TargetAnimatorBase> targetAnimator = getTargetAnimatorFromGltfAnimation(
                    gltfAnimation,
                    gltfAnimationChannel,
                    gltfModel,
                    gltfNodeIndexToGraphicsObjectId,
                    scene.get(),
                    gltfCameraNodeIndex);
            scene->addTargetAnimator(std::move(targetAnimator));
        }
    }

    //TODO right now there is a bug when EmitterData in scene is empty (bc then we try to allocate a buffer of size 0)
    // bypass this by making sure in the scene there is at least 1 emitter material that is used by SOME object

    scene->initBVHsAndTriangleData();

    scene->startTime = std::chrono::high_resolution_clock::now();

    DynamicSceneData &dynamicSceneData = scene->getDynamicSceneData();
    dynamicSceneData.time = 0.0f;
    dynamicSceneData.sqrtSpp = 2;
    dynamicSceneData.maxRayBounces = 3;
    dynamicSceneData.triangleCount = scene->getStaticSceneData().triangles.size();
    dynamicSceneData.filterType = static_cast<std::underlying_type_t<FilterType>>(FilterType::GAUSSIAN);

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

Transform GltfSceneLoader::getTransformFromGltfNodeAsTransform(const tinygltf::Node &node) {
    Transform transform;

    if (!node.translation.empty()) {
        transform.translation = glm::vec3(node.translation[0], node.translation[1], node.translation[2]);
    }

    if (!node.rotation.empty()) {
        transform.rotation = glm::quat(static_cast<float>(node.rotation[3]),
                                       static_cast<float>(node.rotation[0]),
                                       static_cast<float>(node.rotation[1]),
                                       static_cast<float>(node.rotation[2]));
    }

    if (!node.scale.empty()) {
        transform.scale = glm::vec3(node.scale[0], node.scale[1], node.scale[2]);
    }

    return transform;
}

glm::mat4 GltfSceneLoader::getTransformFromGltfNodeAsMat4(const tinygltf::Node &node) {
    return getTransformFromGltfNodeAsTransform(node).getMatrix();

    /*if (!node.translation.empty()) {
        transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
    }

    if (!node.rotation.empty()) {
        auto rotation = glm::quat(static_cast<float>(node.rotation[3]),
                                  static_cast<float>(node.rotation[0]),
                                  static_cast<float>(node.rotation[1]),
                                  static_cast<float>(node.rotation[2]));
        transform = transform * glm::mat4_cast(rotation);
    }

    if (!node.scale.empty()) {
        transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
    }

    return transform;*/
}

Camera GltfSceneLoader::getCameraFromGltfNode(const tinygltf::Node &node, const tinygltf::Camera &gltfCamera) {
    if (gltfCamera.type != "perspective") {
        throw std::runtime_error("non-perspective camera in scene");
    }

    auto camera = Camera();
    auto transform = getTransformFromGltfNodeAsTransform(node);
    camera.transform = transform;
    camera.verticalFov = glm::degrees(static_cast<float>(gltfCamera.perspective.yfov));

    const glm::vec3 cameraPosition = camera.transform.translation;
    const glm::vec3 cameraLookAt = camera.transform.getLookAt();
    std::cout << "\tposition: " << cameraPosition.x << ", "
              << cameraPosition.y << ", " << cameraPosition.z << std::endl;
    std::cout << "\tlookAt: " << cameraLookAt.x << ", "
              << cameraLookAt.y << ", " << cameraLookAt.z << std::endl;

    if (gltfCamera.extras.Has("defocusAngle")) {
        camera.defocusAngle = static_cast<float>(gltfCamera.extras.Get("defocusAngle").GetNumberAsDouble());
    }
    if (gltfCamera.extras.Has("focusDistance")) {
        camera.focusDistance = static_cast<float>(gltfCamera.extras.Get("focusDistance").GetNumberAsDouble());
    }

    return camera;
}

std::shared_ptr<AbstractMesh>
GltfSceneLoader::createMeshFromGltfMesh(const tinygltf::Mesh &mesh, const tinygltf::Model &model) {
    if (mesh.primitives.size() > 1) {
        std::cout << "warning: primitive had more than one element" << std::endl;
    }

    const tinygltf::Primitive &primitive = mesh.primitives[0];

    if (!primitive.attributes.contains("POSITION")) {
        std::cout << "warning: mesh did not contain positions" << std::endl;
    }

    if (!primitive.attributes.contains("NORMAL")) {
        std::cout << "warning: mesh did not contain normals" << std::endl;
    }

    // these accessors are expected to be present for ALL meshes
    const auto &indicesAccessor = model.accessors[primitive.indices];
    const auto &positionsAccessor = model.accessors[primitive.attributes.at("POSITION")];
    const auto &normalsAccessor = model.accessors[primitive.attributes.at("NORMAL")];

    //TODO what if types don't match exactly but are compatible?
    ensureAccessorTypes(indicesAccessor, TINYGLTF_TYPE_SCALAR, TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT);
    ensureAccessorTypes(positionsAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);
    ensureAccessorTypes(normalsAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);

    std::vector<Mesh::Index> indices = accessorToVector<std::size_t, unsigned short>(indicesAccessor, model);
    std::vector<Mesh::Vertex> positions = accessorToVector<glm::vec3>(positionsAccessor, model);
    std::vector<Mesh::Normal> normals = accessorToVector<glm::vec3>(normalsAccessor, model);
    std::vector<Mesh::TexCoord> texCoords;

    // texture coordinates might only be present for SOME meshes
    if (primitive.attributes.contains("TEXCOORD_0")) {
        const auto &texCoordAccessor = model.accessors[primitive.attributes.at("TEXCOORD_0")];
        ensureAccessorTypes(texCoordAccessor, TINYGLTF_TYPE_VEC2, TINYGLTF_COMPONENT_TYPE_FLOAT);
        texCoords = accessorToVector<glm::vec2>(texCoordAccessor, model);
    }

    return std::make_shared<Mesh>(positions, normals, texCoords, indices);
}

void GltfSceneLoader::logModelStats(const tinygltf::Model &model) {
    std::cout << "Model stats" << std::endl
              << "\t# Scenes: " << model.scenes.size() << std::endl
              << "\t# Nodes: " << model.nodes.size() << std::endl
              << "\t# Cameras: " << model.cameras.size() << std::endl
              << "\t# Meshes: " << model.meshes.size() << std::endl
              << "\t# Materials: " << model.materials.size() << std::endl;
    //TODO maybe include other things as well, mainly used for debugging for now
}

Material GltfSceneLoader::getMaterialFromGltfMaterial(const tinygltf::Material &gltfMaterial,
                                                      const std::map<size_t, TextureId> &gltfTextureIndexToSceneTextureIndex) {
    Material material = {};

    std::cout << "Loading material \"" << gltfMaterial.name << "\"" << std::endl;

    for (int i = 0; i < 3; ++i) {
        material.albedo[i] = static_cast<float>(gltfMaterial.pbrMetallicRoughness.baseColorFactor[i]);
    }

    int gltfTextureIndex = gltfMaterial.pbrMetallicRoughness.baseColorTexture.index;
    if (gltfTextureIndex != -1) {
        material.textureType = TextureType::BITMAP;
        auto sceneTextureIndex = gltfTextureIndexToSceneTextureIndex.at(gltfTextureIndex);
        material.genericProperty.w = static_cast<float>(sceneTextureIndex);
    }

    if (!gltfMaterial.extras.Has("type")) {
        std::cout << "\tWarning: Material without type. Assuming diffuse." << std::endl;
        material.type = MaterialType::DIFFUSE;
    } else {
        // values correspond to enum values of enum class MaterialType in config.h
        const int materialType = gltfMaterial.extras.Get("type").GetNumberAsInt();
        material.type = static_cast<MaterialType>(materialType);
    }

    if (material.type == MaterialType::SMOOTH_CONDUCTOR) {
        // read k, or apply default
        if (!gltfMaterial.extras.Has("k") || !gltfMaterial.extras.Get("k").IsArray()
                || gltfMaterial.extras.Get("k").ArrayLen() != 3) {
            std::cout << "\tWarning: Material of type " << static_cast<int>(MaterialType::SMOOTH_CONDUCTOR)
                      << "(Smooth Conductor) is missing value for k (k) or wrong type. Assume [1.0, 1.0, 1.0]."
                      << std::endl;
            material.genericProperty.x = 1.0;
            material.genericProperty.y = 1.0;
            material.genericProperty.z = 1.0;
        } else {
            const auto& array = gltfMaterial.extras.Get("k");
            double kx = array.Get(0).GetNumberAsDouble();
            double ky = array.Get(1).GetNumberAsDouble();
            double kz = array.Get(2).GetNumberAsDouble();
            material.genericProperty.x = static_cast<float>(kx);
            material.genericProperty.y = static_cast<float>(ky);
            material.genericProperty.z = static_cast<float>(kz);
        }

    } else if (material.type == MaterialType::DIELECTRIC) {
        if (!gltfMaterial.extras.Has("indexOfRefraction")) {
            std::cout << "\tWarning: Material of type " << static_cast<int>(MaterialType::DIELECTRIC)
                      << "(Dielectric) is missing value for index of refraction (indexOfRefraction). Assume 1."
                      << std::endl;
            material.genericProperty.x = 1;
        } else {
            auto indexOfRefraction = gltfMaterial.extras.Get("indexOfRefraction").GetNumberAsDouble();
            material.genericProperty.x = static_cast<float>(indexOfRefraction);
        }
    } else if (material.type == MaterialType::EMITTER) {
        if (!gltfMaterial.extras.Has("brightnessFactor")) {
            std::cout << "\tWarning: Material of type " << static_cast<int>(MaterialType::EMITTER)
                      << "(Emitter) is missing value for brightness factor (brightnessFactor). Assume 1."
                      << std::endl;
            material.albedo *= 1;
        } else {
            auto brightnessFactor = gltfMaterial.extras.Get("brightnessFactor").GetNumberAsDouble();
            material.albedo *= static_cast<float>(brightnessFactor);
        }
    } else if (material.type == MaterialType::MIRROR) {
        // nothing to do
    } else if (material.type == MaterialType::ROUGH_CONDUCTOR) {
        // read k, or apply default
        if (!gltfMaterial.extras.Has("k") ||
            !gltfMaterial.extras.Get("k").IsArray() ||
            gltfMaterial.extras.Get("k").ArrayLen() != 3) {
            std::cout << "\tWarning: Material of type "
                      << static_cast<int>(MaterialType::ROUGH_CONDUCTOR)
                      << "(Rough Conductor) is missing value for k (k) or "
                         "wrong type. Assume [1.0, 1.0, 1.0]."
                      << std::endl;
            material.genericProperty.x = 1.0;
            material.genericProperty.y = 1.0;
            material.genericProperty.z = 1.0;
        } else {
            const auto &array = gltfMaterial.extras.Get("k");
            double kx = array.Get(0).GetNumberAsDouble();
            double ky = array.Get(1).GetNumberAsDouble();
            double kz = array.Get(2).GetNumberAsDouble();
            material.genericProperty.x = static_cast<float>(kx);
            material.genericProperty.y = static_cast<float>(ky);
            material.genericProperty.z = static_cast<float>(kz);
        }

        // read roughness factor x
        if (!gltfMaterial.extras.Has("roughnessFactorX")) {
            std::cout << "\tWarning: Material of type "
                      << static_cast<int>(MaterialType::ROUGH_CONDUCTOR)
                      << "(Rough Conductor) is missing value for roughness.x "
                         "(roughnessFactorX). Assume 1."
                      << std::endl;
            material.genericProperty2.x = 1;
        } else {
            auto roughnessFactor =
                gltfMaterial.extras.Get("roughnessFactorX").GetNumberAsDouble();
            material.genericProperty2.x = static_cast<float>(roughnessFactor);
        }

        // read roughness factor y axis
        if (!gltfMaterial.extras.Has("roughnessFactorY")) {
            std::cout << "\tWarning: Material of type "
                      << static_cast<int>(MaterialType::ROUGH_CONDUCTOR)
                      << "(Rough Conductor) is missing value for roughness.y "
                         "(roughnessFactorY). Assume 1."
                      << std::endl;
            material.genericProperty2.y = 1;
        } else {
            auto roughnessFactor =
                gltfMaterial.extras.Get("roughnessFactorY").GetNumberAsDouble();
            material.genericProperty2.y = static_cast<float>(roughnessFactor);
        }
    }

    std::cout << "\ttype: " << static_cast<int>(material.type) << std::endl
              << "\talbedo:" << material.albedo.x << ", " << material.albedo.y
              << ", " << material.albedo.z << std::endl
              << "\tgeneric_property: " << material.genericProperty.x << ", "
              << material.genericProperty.y << ", "
              << material.genericProperty.z << ", "
              << material.genericProperty.w << std::endl
              << "\tgeneric_property2: " << material.genericProperty2.x << ", "
              << material.genericProperty2.y << ", "
              << material.genericProperty2.z << ", "
              << material.genericProperty2.w << std::endl;

    return material;
}

template<typename TypeT>
std::vector<TypeT> bufferViewToVector(const tinygltf::BufferView &bufferView, const tinygltf::Model &model) {
    const auto &gltfBuffer = model.buffers[bufferView.buffer];
    const unsigned char *dataStart = gltfBuffer.data.data();

}

std::unique_ptr<TextureData> GltfSceneLoader::getTextureDataFromGltfTexture(const tinygltf::Texture &texture,
                                                                            const tinygltf::Model &model) {
    std::cout << "Loading texture \"" << texture.name << "\"" << std::endl;

    const auto &gltfImage = model.images.at(texture.source);

    // validate gltf objects
    if (!gltfImage.uri.empty()) {
        //TODO external texture loading
        std::cout << "\tWarning: Texture refers to external file, currently loading not supported" << std::endl;
    }

    auto bufferViewIndex = gltfImage.bufferView;
    if (bufferViewIndex == -1) {
        std::cout << "\tWarning: Texture did not contain reference to buffer view, "
                     "which is currently the only way of texture loading" << std::endl;
        throw std::runtime_error("Failed loading texture: no bufferView reference");
    }

    const auto &bufferView = model.bufferViews.at(bufferViewIndex);
    if (bufferView.byteStride != 0) {
        std::cout << "\tWarning: Buffer view for texture had non-zero byteStride, "
                     "not meaningful in this context" << std::endl;
    }

    // load image data from buffer
    const auto &buffer = model.buffers[bufferView.buffer];
    const unsigned char *dataStart = buffer.data.data() + bufferView.byteOffset;
    int channels;
    int imageWidth;
    int imageHeight;
    unsigned char *imageData = stbi_load_from_memory_wrapper(dataStart,
                                                             static_cast<int>(bufferView.byteLength),
                                                             &imageWidth, &imageHeight,
                                                             &channels);
    if (!imageData) {
        std::cout << "Warning: Failed loading pixel data from gltf file with stb_image" << std::endl;
    }

    //copy into vector, assume 4 components
    std::vector<unsigned char> imageDataVector;
    imageDataVector.assign(imageData, imageData + (imageWidth * imageHeight * 4));

    return std::make_unique<TextureData>(imageWidth, imageHeight, imageDataVector);
}

std::unique_ptr<TargetAnimatorBase>
GltfSceneLoader::getTargetAnimatorFromGltfAnimation(const tinygltf::Animation &animation,
                                                    const tinygltf::AnimationChannel &animationChannel,
                                                    const tinygltf::Model &gltfModel,
                                                    const std::map<std::size_t, GraphicsObjectId> &gltfNodeIndexToGraphicsObjectId,
                                                    Scene *scene,
                                                    const size_t gltfCameraNodeIndex) {

    const auto &gltfAnimationSampler = animation.samplers[animationChannel.sampler];

    const auto gltfTargetNodeIndex = animationChannel.target_node;
    Transform &targetTransform = gltfTargetNodeIndex == gltfCameraNodeIndex
                                 ? scene->getCamera().transform
                                 : scene->getGraphicsObject(gltfNodeIndexToGraphicsObjectId.at(gltfTargetNodeIndex)).transform;

    const auto &inputAccessor = gltfModel.accessors[gltfAnimationSampler.input];
    const auto &outputAccessor = gltfModel.accessors[gltfAnimationSampler.output];

    // input accessor should have time steps as single float
    ensureAccessorTypes(inputAccessor, TINYGLTF_TYPE_SCALAR, TINYGLTF_COMPONENT_TYPE_FLOAT);
    std::vector<float> keyframeTimes = accessorToVector<float>(inputAccessor, gltfModel);

    // for doc on animation accessor types see GLTF spec
    // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#animations
    if (animationChannel.target_path == "translation") {
        // if translation is to be animated, output accessor should be of type VEC3 with float components
        ensureAccessorTypes(outputAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);
        std::vector<glm::vec3> keyframeValues = accessorToVector<glm::vec3>(outputAccessor, gltfModel);

        Animator<glm::vec3> animator;
        for (int i = 0; i < keyframeTimes.size(); ++i) {
            animator.setKeyframe(keyframeTimes[i], keyframeValues[i]);
        }
        animator.interpolationType = InterpolationType::LINEAR;
        animator.calculateInterpolationPoints();
        return std::make_unique<TargetAnimator<glm::vec3>>(targetTransform.translation, animator);

    } else if (animationChannel.target_path == "rotation") {
        // if rotation is to be animated, output accessor should be of type VEC4 with float components
        ensureAccessorTypes(outputAccessor, TINYGLTF_TYPE_VEC4, TINYGLTF_COMPONENT_TYPE_FLOAT);
        std::vector<glm::vec4> keyframeValues = accessorToVector<glm::vec4>(outputAccessor, gltfModel);

        Animator<glm::quat> animator;
        for (int i = 0; i < keyframeTimes.size(); ++i) {
            glm::vec4 value = keyframeValues[i];
            animator.setKeyframe(keyframeTimes[i], glm::quat(value[3], value[0], value[1], value[2]));
        }
        animator.interpolationType = InterpolationType::LINEAR;
        animator.calculateInterpolationPoints();
        return std::make_unique<TargetAnimator<glm::quat>>(targetTransform.rotation, animator);

    } else if (animationChannel.target_path == "scale") {
        // if scale is to be animated, output accessor should be of type VEC3 with float components
        ensureAccessorTypes(outputAccessor, TINYGLTF_TYPE_VEC3, TINYGLTF_COMPONENT_TYPE_FLOAT);
        std::vector<glm::vec3> keyframeValues = accessorToVector<glm::vec3>(outputAccessor, gltfModel);

        Animator<glm::vec3> animator;
        for (int i = 0; i < keyframeTimes.size(); ++i) {
            animator.setKeyframe(keyframeTimes[i], keyframeValues[i]);
        }
        animator.interpolationType = InterpolationType::LINEAR;
        animator.calculateInterpolationPoints();
        return std::make_unique<TargetAnimator<glm::vec3>>(targetTransform.scale, animator);

    }

    throw std::runtime_error("Failed loading animation: Unsupported animation target path \""
                             + animationChannel.target_path + "\"");
}
