#pragma once

#include "config.h"
#include "input_handler.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "triangle.h"

struct DynamicSceneData {
    glm::vec3 camPixel00Location;
    int triangleCount;
    glm::vec3 pixelDeltaU;
    float time;
    glm::vec3 pixelDeltaV;
    int sqrtSpp;
    glm::vec3 camPosition;
    float defocusAngle;
    glm::vec3 camDefocusDiskVertical;
    int maxRayBounces;
    glm::vec3 camDefocusDiskHorizontal;
    int filterType;
};

// TODO move to own header file
class Camera {
public:
    Camera() = default;
    Camera(DynamicSceneData &dynamicSceneData);

    // need to call update() after changing any of these values
    glm::vec3 position;
    glm::vec3 lookAt; // only gives camera orientation
    float focusDistance = 100.0f;
    glm::vec3 viewUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float verticalFov = 35.0f; // in degrees
    float defocusAngle = 0.0f;
    int width;
    int height;

    // updates base vectors and DynamicSceneData according to fields
    void updateDynamicSceneData();

    void translateLocal(const glm::vec3 &translation);

    DynamicSceneData *dynamicSceneData = nullptr;

private:
    glm::vec3 w, u, v;
};

struct EmitterData {
    /**
     * @brief The use case are:
     *  - x: start triangle index
     *  - y: end triangle index
     *  - z: area of the emitter
     *  - w: index of the top level leaf node
     */
    glm::vec4 properties;
};

struct Material {
    MaterialType type;
    glm::vec3 albedo;
    glm::vec4 genericProperty;
    TextureType textureType = TextureType::UNDEFINED;
};

struct GraphicsObject {
    size_t meshId;
    size_t materialId;
    glm::mat4 transform;

    GraphicsObject() = default;
    GraphicsObject(size_t meshId, size_t materialId, glm::mat4 transform);

    // TODO avoid using both, pointers and indices
    AbstractMesh *mesh;
    Material *material;

    BoundingBox getBoundingBox() const;
};

struct StaticSceneData {
    std::vector<Triangle> triangles;
    std::vector<LinearBVHNode> topLevelBVH;
    std::vector<LinearBVHNode> bottomLevelBVH;
    std::vector<uint32_t> triangleIndices;
    std::vector<uint32_t> objMeshIndices;
    std::unordered_map<size_t, TopLevelLeafNode> meshIdToTopLevelLeafNode;
    std::vector<EmitterData> emitterData;
};

class Scene {
public:
    Scene(int width, int height);

    int width, height;
    std::chrono::high_resolution_clock::time_point startTime;

    //TODO refactor
    // - make private
    // - add possibility to load textures from other sources than single image file
    //   (e.g. already in memory or load from some binary file format e.g. gltf/glb)
    //
    // the only reason for storing the file names here is for deferring file-loading
    // because GPU upload happens later and we dont want to store all the texture in RAM until then
    // we could instead provide a general way of retrieving pixel contents from some source generically
    // example:
    //  base class TextureLoader with method std::vector<unsigned char> load()
    //  impl PngTextureLoader(string path)
    //  impl GlbTextureLoader(string gltfPath, int textureId)
    // also I think we should map to material id rather than to mesh id or even just to GraphicsObject id
    std::unordered_map<size_t, std::string> meshIdToImagePath;

    void setCamera(const Camera &camera);

    Camera &getCamera();

    /**
     * @brief Prepares BVH data structure and triangle list for usage in shader.
     */
    void initBVHsAndTriangleData();

    size_t addMesh(const std::shared_ptr<AbstractMesh> &mesh);

    size_t addMaterial(const Material &material);

    void addGraphicsObject(GraphicsObject object);

    DynamicSceneData& getDynamicSceneData();
    const DynamicSceneData& getDynamicSceneData() const;
    const StaticSceneData& getStaticSceneData() const;

    /**
     * @brief Adds a default texture "none.png" if no textures path is defined.
     * Throws an error if the textures directory, or the file is not found.
     */
    void addDefaultTextures();

    /**
     * @brief Validates the current state of the scene and throws an error if
     * something is not found to be valid.
     */
    void validateScene();

    void updateSceneTime();

private:
    /**
     * Used by shader for rendering. Transferred (member-wise) to GPU only once.
     */
    StaticSceneData staticSceneData;

    /**
     * Used by shader for rendering. Transferred (as a whole) to GPU every frame.
     */
    DynamicSceneData dynamicSceneData;

    Camera camera = Camera(dynamicSceneData);

    std::vector<std::shared_ptr<AbstractMesh>> meshes;
    std::vector<BVH> bottomLevelBVHs;
    std::vector<Material> materials;
    std::vector<GraphicsObject> objects;

    /**
     * @brief Updates this->staticSceneData.triangleIndices with the provided indices. Does not check
     * whether provided indices already contained in this->staticSceneData.triangleIndices (i.e.
     * caller responsibility).
     *
     * @param newIndices new triangle indices of a mesh
     * @param applyTransform if true, applies offset to each new index by
     * accounting current amount of triangle indices
     * @return transformed new indices, if applyTransform is true, otherwise
     * newIndices
     */
    std::vector<uint32_t>
    updateTriangleIndices(const std::vector<uint32_t> &newIndices,
                          const bool applyTransform = false);
    /**
     * @brief During loading an ObjMesh a (bottom level) BVH is built (see
     * ObjMesh::load). Since we would like to pass every bvh (i.e.
     * ObjMesh::linearBVHNodes) in a single array (i.e. each
     * ObjMesh::linearBVHNodes is concatanated into one array), we need to
     * update the LinearBVHNode::childIndex of each interior and leaf node. Not
     * doing this would lead to ununique childIndex values. Hence this method
     * updates each interior and leaf node' childIndex value and finally places
     * it into the bottom level BVH.
     *
     * @param nodes nodes to update (ObjMesh::linearBVHNodes).
     * @param nodesConsumed nodes that are already updated, beware that this is
     * a non-const reference.
     * @param triangleIndexConsumed triangle indices that are already accounted,
     * beware that this is a non-const reference.
     * @param trianglesSize amount of triangles that an ObjMesh has.
     */
    void updateBottomLevelBVHNodes(std::vector<LinearBVHNode> &nodes,
                                   int &nodesConsumed,
                                   int &triangleIndexConsumed,
                                   const int trianglesSize);
    /**
     * @brief Updates Scene::topLevelLeafNodes taking into account consumed
     * nodes. See also Scene::updateBottomLevelBVHNodes().
     * @param nodesConsumed nodes that are already updated
     * @param model model matrix of the Mesh
     * @param meshId id of the mesh
     * @param materialType material type of the mesh
     * @param genericProperty generic property of the mesh
     * @param albedo albedo of the mesh
     * @param textureType texture type of the mesh
     * @param hasTexCoord positive if it has texture coordinates
     */
    void updateTopLevelLeafNodes(const int nodesConsumed,
                                 const glm::mat4 &model, const size_t meshId,
                                 const MaterialType materialType,
                                 const glm::vec4 &genericProperty,
                                 const glm::vec3 &albedo,
                                 const TextureType textureType,
                                 const int hasTexCoord);
};
