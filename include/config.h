#pragma once

#include <vulkan/vulkan.hpp>
#include <glfw/glfw3.h>
#include <iostream>
#include <vector>
#include <set>
#include <string>
#include <optional>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <math.h>
#include <limits>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include <thread>
#include <mutex>

# define M_PI 3.14159265358979323846  /* pi */
const size_t MAX_TEXTURES = 8;

/**
 * @brief Represents a BVH node. For efficiency reasons parameters
 * primitiveCount and childIndex have different roles depending on whether node
 * is a leaf or interior node.
 * @param minCorner minimum corner of the bounding box
 * @param primitiveCount amount of primitives. If primitiveCount > 0, we have a
 * leaf node. Otherwise, it represents (negated) split axis of an interior node.
 * @param maxCorner maximum corner of the bounding box
 * @param childIndex represents a child index. If it's a leaf node it
 * represents primitiveOffset (i.e. triangle indices index), otherwise
 * secondChildOffset (pointer to the "right" child, remember left child comes
 * always immediately after ). See also PBRT (e.g. Fig. 7.11 Linear Layout of a
 * BVH in Memory is a good description), Pharr et al. chapter 7.
 * @note Naming can be definitly improved.
 */
struct LinearBVHNode {
    glm::vec3 minCorner;
    int primitiveCount;
    glm::vec3 maxCorner;
    int childIndex;
};

struct TopLevelLeafNode {
    glm::mat4 model;
    glm::mat4 inverseModel;
    // (**mainProperties**) The use case are:
    //      *  - x: bottomLevelRootIndex
    //      *  - y: materialType of the bottom level.
    //      *  - z: textureType of the bottom level.
    //      *  - w: positive integer if it has texture coordinates.
    glm::vec<4, int> mainProperties;
    // (**genericProperty**) The use case are:
    //      * 1. Parameter for material type:
    //      *  - MaterialType.DIFFUSE:
    //      *    - w: Texture index. (cast to int)
    //      *  - MaterialType.MIRROR: no use case.
    //      *  - MaterialType.SMOOTH_CONDUCTOR:
    //      *    - x: Red component of imaginary index of refraction.
    //      *    - y: Green component of imaginary index of refraction.
    //      *    - z: Blue component of imaginary index of refraction.
    //      *    - w: Texture index. (cast to int, only used if textureType is BITMAP)
    //      *    - Rest: Padding.
    //      *  - MaterialType.Dielectric:
    //      *    - x: Index of refraction.
    //      *    - Rest: Padding.
    glm::vec4 genericProperty;
    // (**genericProperty2**) The use case are:
    //      * 1. Parameter for material type:
    //      *  - MaterialType.ROUGH_CONDUCTOR:
    //      *    - x: roughness term for x
    //      *    - y: roughness term for y
    //      *    - Rest: Padding.
    //      *  - Rest: None:
    glm::vec4 genericProperty2;
    glm::vec4 albedo;
};

enum class PipelineTypes {
    RAYTRACE,
};

enum class DescriptorSetTypes {
    RAYTRACE_SET_0, RAYTRACE_SET_1
};

enum class MaterialType {
    DIFFUSE = 0,
    // We very closely follow PBRT implementation of smooth conductors. However,
    // PBRT implements spectral values for the index of refraction value. We
    // only use RGB's to represent the complex index of refraction value. Hence,
    // smooth conductors require one real (albedo) and one imaginary (eta)
    // parameter to represent them. The `albedo` can be passed over to
    // `Material.albedo` and `eta` to `Material.genericProperty.xyz`.
    SMOOTH_CONDUCTOR = 1,
    DIELECTRIC = 2,
    EMITTER = 3,
    MIRROR = 4,
    // The counter part of Smooth Conductor BRDF. We again very closely follow
    // the PBRT implementation. We employ Trowbridge-Reitz 75 (a.k.a GGX Walter
    // et al. 07) distribtution to obtain a microfacet normal distribution. PBRT
    // names rough conductors also the Torrance-Sparrow BRDF. Beware that, as
    // in Mitsuba (Jakob et al.), we divide conductors into two different
    // types: rough and smooth conductors.
    ROUGH_CONDUCTOR = 5,
};

enum class FilterType {
    UNDEFINED = 0,
    GAUSSIAN = 1,
    MITCHELL_NETRAVALI = 2,
    MEDIAN = 3,
    ADAPTIVE_MEDIAN = 4
};

/**
 * @brief Represents types of textures.
 * 
 * - UNDEFINED: No texture.
 * - CHECKERED: Checkered texture.
 * - BITMAP: Bitmap texture.
 */
enum class TextureType { 
    UNDEFINED = 0,
    CHECKERED = 1,
    BITMAP = 2
};

std::vector<std::string> split(std::string line, std::string delimiter);
/**
 * @brief Throws a runtime error, if directory does not exist or accesible.
 * @param dirPath directory path to check
 */
void checkDirectoryExist(const std::string& dirPath);
/**
 * @brief Throws a runtime error, if file does not exist or accesible.
 * @param filePath file path to check
 */
void checkFileExist(const std::string& dirPath);
/**
 * @brief Throws a runtime error, if one of the file does not exist.
 * @param filePath file path to check
 */
void checkFilesExist(const std::vector<std::string>& filePaths);