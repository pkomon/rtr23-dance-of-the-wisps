#pragma once

#include "config.h"
#include "input_handler.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "triangle.h"

struct SceneData {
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
    Camera(SceneData &sceneData);

    // need to call update() after changing any of these values
    glm::vec3 position;
    glm::vec3 lookAt; // only gives camera orientation
    float focusDistance = 100.0f;
    glm::vec3 viewUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float verticalFov = 35.0f; // in degrees
    float defocusAngle = 0.0f;
    int width;
    int height;

    // updates base vectors and SceneData according to fields
    void update();

    void translateLocal(const glm::vec3 &translation);

    SceneData *sceneData = nullptr;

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

    // TODO avoid using both, pointers and indices
    AbstractMesh *mesh;
    Material *material;

    BoundingBox getBoundingBox() const;
};

struct MeshBvhPair {
    Mesh mesh;
    BVH bvh;
};

class Scene {
public:
    Scene(int width, int height);

    std::vector<LinearBVHNode> topLevelBVH;
    std::vector<uint32_t> objMeshIndices;
    std::unordered_map<size_t, TopLevelLeafNode> meshIdTotopLevelLeafNode;
    std::vector<Triangle> triangles;
    std::vector<LinearBVHNode> bottomLevelBVH;
    std::vector<uint32_t> triangleIndices;
    std::vector<EmitterData> emitterData;
    SceneData sceneData;
    int width, height;
    std::chrono::high_resolution_clock::time_point startTime;

    std::vector<std::shared_ptr<AbstractMesh>> meshes;
    std::vector<BVH> bottomLevelBVHs;
    std::vector<Material> materials;
    std::vector<GraphicsObject> objects;
    std::unordered_map<size_t, std::string> meshIdToImagePath;

    void setCamera(const Camera &camera);
    Camera &getCamera();
    void initCornellBoxScene();
    void initScene();
    size_t addMesh(const std::shared_ptr<AbstractMesh> &mesh);
    size_t addMaterial(const Material &material);
    /**
     * @brief Adds a default texture "none.png" if no textures path is defined.
     * Throws an error if the textures directory, or the file is not found.
     */
    void addDefaultTextures();
    /**
     * @brief Controls the current state of the scene and throws an error if
     * something is not found to be valid.
     */
    void controlScene();
    void updateSceneTime();

private:
    Camera camera = Camera(sceneData);

    void initCornellBoxSceneData();
    void initCornellBoxMeshData();

    /**
     * @brief Updates triangleIndices with the provided indices. Does not check
     * whether provided indices already contained in this.triangleIndices (i.e.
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
