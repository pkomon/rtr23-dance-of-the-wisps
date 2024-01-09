#include "hardcoded_scenes.h"

void initCornellBoxMeshData(Scene &scene);

void initCornellBoxSceneData(Scene &scene);

std::unique_ptr<Scene> createCornellBoxScene(int width, int height) {
    auto scene = std::make_unique<Scene>(width, height);

    auto startTime = std::chrono::high_resolution_clock::now();
    initCornellBoxMeshData(*scene);
    initCornellBoxSceneData(*scene);
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Scene (including bottom and top level BVH) built in "
              << duration.count() << "s." << std::endl;

    return scene;
}

void addCameraAnimation(Scene &scene) {

    auto animator = Animator<glm::vec3>();
    animator.interpolationType = InterpolationType::LINEAR;
    animator.setKeyframe(0.0f, {0.0f, 0.0f, 100.0f});
    animator.setKeyframe(5.0f, {50.0f, 0.0f, 100.0f});
    animator.setKeyframe(10.0f, {0.0f, 0.0f, 100.0f});
    animator.setKeyframe(15.0f, {-50.0f, 0.0f, 100.0f});
    animator.setKeyframe(20.0f, {0.0f, 0.0f, 100.0f});
    animator.calculateInterpolationPoints();

    std::unique_ptr<TargetAnimatorBase> cameraPositionAnimator =
        std::make_unique<TargetAnimator<glm::vec3>>(
            scene.getCamera().transform.translation, animator);
    scene.addTargetAnimator(std::move(cameraPositionAnimator));

    auto animatorRotation = Animator<glm::quat>();
    animatorRotation.interpolationType = InterpolationType::LINEAR;
    animatorRotation.setKeyframe(0.0f, glm::quat(glm::vec3(0.0f)));
    animatorRotation.setKeyframe(
        5.0f, glm::quat(glm::vec3(0.0f, glm::atan(1.0f / 2.0f), 0.0f)));
    animatorRotation.setKeyframe(10.0f, glm::quat(glm::vec3(0.0f)));
    animatorRotation.setKeyframe(
        15.0f, glm::quat(glm::vec3(0.0f, -glm::atan(1.0f / 2.0f), 0.0f)));
    animatorRotation.setKeyframe(20.0f, glm::quat(glm::vec3(0.0f)));
    animatorRotation.calculateInterpolationPoints();

    std::unique_ptr<TargetAnimatorBase> cameraRotationAnimator =
        std::make_unique<TargetAnimator<glm::quat>>(
            scene.getCamera().transform.rotation, animatorRotation);
    scene.addTargetAnimator(std::move(cameraRotationAnimator));
}

void addObjectAnimationForHardcodedScene(Scene &scene) {

    GraphicsObjectId graphicsObjectId = 7; // which one is this? maybe the box itself?
    auto& graphicsObject = scene.getGraphicsObject(graphicsObjectId);

    auto positionAnimator = Animator<glm::vec3>();
    positionAnimator.interpolationType = InterpolationType::LINEAR;
    positionAnimator.setKeyframe(0.0f, graphicsObject.transform.translation);
    //positionAnimator.setKeyframe(5.0f, graphicsObject.transform.translation + glm::vec3(25.0f, 0.0f, 0.0f));
    positionAnimator.setKeyframe(10.0f, graphicsObject.transform.translation + glm::vec3(0.0f, -40.0f, 0.0f));
    //positionAnimator.setKeyframe(15.0f, graphicsObject.transform.translation - glm::vec3(25.0f, 0.0f, 0.0f));
    //positionAnimator.setKeyframe(20.0f, graphicsObject.transform.translation);
    positionAnimator.calculateInterpolationPoints();

    std::unique_ptr<TargetAnimatorBase> positionTargetAnimator =
            std::make_unique<TargetAnimator<glm::vec3>>(
                    graphicsObject.transform.translation, positionAnimator);
    scene.addTargetAnimator(std::move(positionTargetAnimator));


    GraphicsObjectId graphicsObjectId2 = 5; // which one is this? maybe the box itself?
    auto& graphicsObject2 = scene.getGraphicsObject(graphicsObjectId2);

    auto rotationAnimator = Animator<glm::quat>();
    rotationAnimator.interpolationType = InterpolationType::LINEAR;
    rotationAnimator.setKeyframe(0.0f, graphicsObject2.transform.rotation);
    rotationAnimator.setKeyframe(10.0f,
         glm::normalize(glm::angleAxis(glm::radians(90.0f), glm::vec3(0,1,0))) * graphicsObject2.transform.rotation);
    rotationAnimator.calculateInterpolationPoints();

    std::unique_ptr<TargetAnimatorBase> rotationTargetAnimator =
            std::make_unique<TargetAnimator<glm::quat>>(
                    graphicsObject2.transform.rotation, rotationAnimator);
    scene.addTargetAnimator(std::move(rotationTargetAnimator));

}

void initCornellBoxMeshData(Scene &scene) {
    // current path should be project root
    const auto currentPath =
        std::filesystem::current_path(); // this should be root
    const std::string modelsPathStr{currentPath.string() +
                                    std::string("\\models")};
    checkDirectoryExist(modelsPathStr);

    const std::string texturesPathStr{currentPath.string() +
                                      std::string("\\textures")};
    checkDirectoryExist(texturesPathStr);

    // ObjMesh paths
    std::vector<std::string> filePaths;
    std::string cornellBoxDirPath = modelsPathStr + "\\cornell_box";
    checkDirectoryExist(cornellBoxDirPath);
    std::string cBoxBasePath = cornellBoxDirPath + "\\cbox_base.obj";
    filePaths.push_back(cBoxBasePath);
    std::string cBoxRedPath = cornellBoxDirPath + "\\cbox_red.obj";
    filePaths.push_back(cBoxRedPath);
    std::string cBoxGreenPath = cornellBoxDirPath + "\\cbox_green.obj";
    filePaths.push_back(cBoxGreenPath);
    std::string smallBoxPath = cornellBoxDirPath + "\\small_box.obj";
    filePaths.push_back(smallBoxPath);
    std::string largeBoxPath = cornellBoxDirPath + "\\large_box.obj";
    filePaths.push_back(largeBoxPath);
    std::string lightPanelPath = cornellBoxDirPath + "\\light.obj";
    filePaths.push_back(lightPanelPath);
    std::string bunnyPath = cornellBoxDirPath + "\\bunny_low_poly.obj";
    filePaths.push_back(bunnyPath);
    std::string dragonPath = cornellBoxDirPath + "\\dragon_low_poly.obj";
    filePaths.push_back(dragonPath);
    std::string smallSpherePath = cornellBoxDirPath + "\\small_sphere.obj";
    filePaths.push_back(smallSpherePath);

    // textures paths
    std::string bricksJpgPath = texturesPathStr + "\\bricks.jpg";
    filePaths.push_back(bricksJpgPath);
    std::string greenAlgPngPath =
        texturesPathStr + "\\green-alginate-cescg.png";
    filePaths.push_back(greenAlgPngPath);

    checkFilesExist(filePaths);

    // create textures
    TextureId bricksTextureId = scene.addTexture(std::make_unique<FileTextureData>(bricksJpgPath));
    TextureId algTextureId = scene.addTexture(std::make_unique<FileTextureData>(greenAlgPngPath));

    // create materials
    int diffuseMaterialId = scene.addMaterial(
        {MaterialType::DIFFUSE, glm::vec3(0.5f), glm::vec4(0.0f)});
    int diffuseMaterialWithTextureId = scene.addMaterial(
        {MaterialType::DIFFUSE, glm::vec3(1.0f, 0.0f, 0.0f),
         glm::vec4(0.0f, 0.0f, 0.0f, static_cast<float>(bricksTextureId)),
         glm::vec4(0.0f), TextureType::BITMAP});
    int diffuseMaterialWithTexture2Id = scene.addMaterial(
        {MaterialType::DIFFUSE, glm::vec3(0.0f, 1.0f, 0.0f),
         glm::vec4(0.0f, 0.0f, 0.0f, static_cast<float>(algTextureId)),
         glm::vec4(0.0f), TextureType::BITMAP});
    int emitterMaterialId = scene.addMaterial(
        {MaterialType::EMITTER, glm::vec3(40.0f), glm::vec4(0.0f)});
    int dielectricMaterialId =
        scene.addMaterial({MaterialType::DIELECTRIC, glm::vec3(0.0f),
                           glm::vec4(1.5f, 0.0f, 0.0f, 0.0f)});
    int mirrorMaterialId = scene.addMaterial(
        {MaterialType::MIRROR, glm::vec3(0.0f), glm::vec4(0.0f)});

    // Gold value, taken from:
    // https://chris.hindefjord.se/resources/rgb-ior-metals/
    // IOR (real part), albedo: 0.18299 0.42108 1.37340
    // IOR (imaginary part), albedo: 3.4242 2.34590 1.77040
    int smoothConductorId = scene.addMaterial(
        {MaterialType::SMOOTH_CONDUCTOR, glm::vec3(0.18299, 0.42108, 1.37340),
         glm::vec4(3.4242, 2.34590, 1.77040, 0.0)});

    // Copper value, taken from:
    // https://chris.hindefjord.se/resources/rgb-ior-metals/
    // IOR (real part), albedo: 0.27105 0.67693 1.31640
    // IOR (imaginary part), albedo: 3.60920 2.62480 2.29210
    int roughConductorMaterialId = scene.addMaterial(
        {MaterialType::ROUGH_CONDUCTOR, glm::vec3(0.27105, 0.67693, 1.31640),
         glm::vec4(3.60920, 2.62480, 2.29210, 0.0),
         glm::vec4(0.3, 0.3, 0.0, 0.0)});

    // load meshes
    auto cBoxBaseMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxBaseMesh->load(cBoxBasePath);
    auto cBoxBaseMeshIndex = scene.addMesh(cBoxBaseMesh);

    auto cBoxRedMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxRedMesh->load(cBoxRedPath);
    auto cBoxRedMeshIndex = scene.addMesh(cBoxRedMesh);

    auto cBoxGreenMesh = std::make_shared<vkMesh::ObjMesh>();
    cBoxGreenMesh->load(cBoxGreenPath);
    auto cBoxGreenMeshIndex = scene.addMesh(cBoxGreenMesh);

    auto smallBox = std::make_shared<vkMesh::ObjMesh>();
    smallBox->load(smallBoxPath);
    auto smallBoxMeshIndex = scene.addMesh(smallBox);

    auto largeBox = std::make_shared<vkMesh::ObjMesh>();
    largeBox->load(largeBoxPath);
    auto largeBoxMeshIndex = scene.addMesh(largeBox);

    auto bunny = std::make_shared<vkMesh::ObjMesh>();
    bunny->load(bunnyPath);
    auto bunnyMeshIndex = scene.addMesh(bunny);

    auto dragon = std::make_shared<vkMesh::ObjMesh>();
    dragon->load(dragonPath);
    auto dragonMeshIndex = scene.addMesh(dragon);

    auto lightPanelMesh = std::make_shared<vkMesh::ObjMesh>();
    lightPanelMesh->load(lightPanelPath);
    auto emitterMeshIndex = scene.addMesh(lightPanelMesh);

    auto smallSphereMesh = std::make_shared<vkMesh::ObjMesh>();
    smallSphereMesh->load(smallSpherePath);
    auto smallSphereMeshIndex = scene.addMesh(smallSphereMesh);

    // create graphics objects, can reuse materials and meshes arbitrarily
    scene.addGraphicsObject(
        GraphicsObject(cBoxBaseMeshIndex, diffuseMaterialId, Transform()));
    scene.addGraphicsObject(GraphicsObject(
        cBoxRedMeshIndex, diffuseMaterialWithTextureId, Transform()));
    scene.addGraphicsObject(GraphicsObject(
        cBoxGreenMeshIndex, diffuseMaterialWithTexture2Id, Transform()));
    scene.addGraphicsObject(
        GraphicsObject(smallBoxMeshIndex, diffuseMaterialId, Transform()));

    Transform smallBox2Transform;
    smallBox2Transform.translation = glm::vec3(-10.0f, 0.0f, 0.0f);
    smallBox2Transform.scale = glm::vec3(0.5f);

    scene.addGraphicsObject(GraphicsObject(smallBoxMeshIndex, diffuseMaterialId,
                                           smallBox2Transform));

    scene.addGraphicsObject(
        GraphicsObject(bunnyMeshIndex, smoothConductorId, Transform()));
    scene.addGraphicsObject(
        GraphicsObject(largeBoxMeshIndex, diffuseMaterialId, Transform()));
    scene.addGraphicsObject(
        GraphicsObject(emitterMeshIndex, emitterMaterialId, Transform()));
    scene.addGraphicsObject(
        GraphicsObject(dragonMeshIndex, dielectricMaterialId, Transform()));
    scene.addGraphicsObject(GraphicsObject(
        smallSphereMeshIndex, roughConductorMaterialId, Transform()));

    scene.initBVHsAndTriangleData();
}

void initCornellBoxSceneData(Scene &scene) {
    scene.startTime = std::chrono::high_resolution_clock::now();

    DynamicSceneData &dynamicSceneData = scene.getDynamicSceneData();
    dynamicSceneData.time = 0.0f;
    dynamicSceneData.sqrtSpp = 2;
    dynamicSceneData.maxRayBounces = 3;
    dynamicSceneData.triangleCount =
        scene.getStaticSceneData().triangles.size();
    dynamicSceneData.filterType =
        static_cast<std::underlying_type_t<FilterType>>(FilterType::GAUSSIAN);

    Camera camera;
    camera.width = scene.width;
    camera.height = scene.height;
    camera.transform.translation = {0.0f, 0.0f, 100.0f};
    camera.transform.lookAt(glm::vec3(0.0f, 0.0f, -1.0f));
    camera.verticalFov = 35.0f;
    camera.defocusAngle = 0.1f;
    scene.setCamera(camera);
}
