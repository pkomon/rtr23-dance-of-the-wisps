#pragma once

#include <map>
#include "config.h"
#include "input_handler.h"
#include "mesh.h"
#include "obj_mesh.h"
#include "triangle.h"
#include "camera.h"
#include "animator.h"
#include "texture_data.h"

struct DynamicSceneData {
    glm::vec3 camPixel00Location;
    int triangleCount; //TODO this isn't really dynamic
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
    glm::vec4 genericProperty2;
    TextureType textureType = TextureType::UNDEFINED;
};

using MeshId = std::size_t;
using MaterialId = std::size_t;
using GraphicsObjectId = std::size_t;
using TextureId = std::size_t;

struct GraphicsObject {
    MeshId meshId;
    MaterialId materialId;
    Transform transform;

    GraphicsObject() = default;
    GraphicsObject(MeshId meshId, MaterialId materialId, const Transform &transform);

    // TODO avoid using both, pointers and indices
    AbstractMesh *mesh = nullptr;
    Material *material = nullptr;

    BoundingBox getBoundingBox() const;
};

struct StaticSceneData {
    std::vector<Triangle> triangles;
    std::vector<LinearBVHNode> topLevelBVH;
    std::vector<LinearBVHNode> bottomLevelBVH;
    std::vector<uint32_t> triangleIndices;
    std::vector<uint32_t> objMeshIndices;
    std::map<GraphicsObjectId, TopLevelLeafNode> graphicsObjectIdToTopLevelLeafNode;
    std::vector<EmitterData> emitterData;
};

class Scene {
public:
    Scene(int width, int height);

    int width, height;
    std::chrono::high_resolution_clock::time_point startTime;

    void setCamera(const Camera &camera);

    Camera &getCamera();

    /**
     * @brief Prepares BVH data structure and triangle list for usage in shader.
     */
    void initBVHsAndTriangleData();

    MeshId addMesh(const std::shared_ptr<AbstractMesh> &mesh);

    TextureId addTexture(std::unique_ptr<TextureData> textureData);

    MaterialId addMaterial(const Material &material);

    GraphicsObjectId addGraphicsObject(GraphicsObject object);
    GraphicsObject& getGraphicsObject(GraphicsObjectId id);
    //TODO ugly, think about how exactly we want to use GraphicsObject/TopLevelLeafNode
    TopLevelLeafNode& getTopLevelLeafNode(GraphicsObjectId id);

    void addTargetAnimator(std::unique_ptr<TargetAnimatorBase> targetAnimator);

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

    void update();

    std::vector<std::unique_ptr<TextureData>> &getTextures();

    void setUpdateEnabled(bool enabled);

private:
    /**
     * Used by shader for rendering. Transferred (member-wise) to GPU only once.
     */
    StaticSceneData staticSceneData{};

    /**
     * Used by shader for rendering. Transferred (as a whole) to GPU every frame.
     */
    DynamicSceneData dynamicSceneData{};

    Camera camera = Camera(dynamicSceneData);

    std::vector<std::shared_ptr<AbstractMesh>> meshes;
    std::vector<BVH> bottomLevelBVHs;
    std::vector<Material> materials;
    std::vector<std::unique_ptr<TextureData>> textures;
    std::vector<GraphicsObject> objects;

    std::vector<std::unique_ptr<TargetAnimatorBase>> targetAnimators;

    bool updateEnabled = true;

    void fillGraphicsObjectPointers();
    void buildTopLevelBvh();
    void updateSceneTime();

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
     * @param graphicsObjectId id of the graphics object
     * @param materialType material type of the mesh
     * @param genericProperty generic property of the mesh
     * @param genericProperty2 second generic property of the mesh
     * @param albedo albedo of the mesh
     * @param textureType texture type of the mesh
     * @param hasTexCoord positive if it has texture coordinates
     * 
     * @note What a legendary method. They should teach this type of
    *  software dev. at universities for years to come. (-Can)
     */
    void updateTopLevelLeafNodes(const int nodesConsumed,
                                 const glm::mat4 &model,
                                 const GraphicsObjectId graphicsObjectId,
                                 const MaterialType materialType,
                                 const glm::vec4 &genericProperty,
                                 const glm::vec4 &genericProperty2,
                                 const glm::vec3 &albedo,
                                 const TextureType textureType,
                                 const int hasTexCoord);
};
