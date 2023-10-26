#include "obj_mesh.h"
#include <numeric>
#include "bvh.h"

vkMesh::ObjMesh::ObjMesh(const MaterialType &materialType,
                         const glm::vec3 &albedo,
                         const glm::vec4 &genericProperty)
    : materialType(materialType), albedo(albedo),
      genericProperty(genericProperty) {}

void vkMesh::ObjMesh::load(const std::string &fileName,
                           glm::mat4 preTransform) {

    this->preTransform = preTransform;

    std::ifstream file;
    std::string line;
    std::vector<std::string> words;

    file.open(fileName.data());
    while (std::getline(file, line)) {
        words = split(line, " ");

        if (!words[0].compare("v")) {
            readVertexData(words);
        }
        if (!words[0].compare("vt")) {
            readTexcoordData(words);
        }
        if (!words[0].compare("vn")) {
            readNormalData(words);
        }
        if (!words[0].compare("f")) {
            readFaceData(words);
        }
    }

    file.close();
    
    // build bottom level BVH
    BVH bvh(16, PartitionStrategy::SurfaceAreaHeuristic);
    bvh.build(triangles);
    triangleIndices.swap(bvh.primitiveIndices);
    linearBVHNodes.swap(bvh.linearBVHNodes);
}

void vkMesh::ObjMesh::readVertexData(const std::vector<std::string> &words) {
    glm::vec4 new_vertex = glm::vec4(std::stof(words[1]), std::stof(words[2]),
                                     std::stof(words[3]), 1.0f);
    glm::vec3 transformed_vertex = glm::vec3(preTransform * new_vertex);
    v.push_back(transformed_vertex);
    bBox = BoundingBox::Merge(bBox, transformed_vertex);
}

void vkMesh::ObjMesh::readTexcoordData(const std::vector<std::string> &words) {
    glm::vec2 new_texcoord =
        glm::vec2(std::stof(words[1]), std::stof(words[2]));
    vt.push_back(new_texcoord);
}

void vkMesh::ObjMesh::readNormalData(const std::vector<std::string> &words) {
    glm::vec4 new_normal = glm::vec4(std::stof(words[1]), std::stof(words[2]),
                                     std::stof(words[3]), 0.0f);
    glm::vec3 transformed_normal = glm::vec3(preTransform * new_normal);
    vn.push_back(transformed_normal);
}

void vkMesh::ObjMesh::readFaceData(const std::vector<std::string> &words) {

    size_t triangleCount = words.size() - 3;

    for (int i = 0; i < triangleCount; ++i) {
        Triangle triangle = {};
        readCorner(words[1], triangle.cornerA, triangle.normalA);
        readCorner(words[2 + i], triangle.cornerB, triangle.normalB);
        readCorner(words[3 + i], triangle.cornerC, triangle.normalC);
        triangle.albedo = albedo;
        triangle.genericProperty = genericProperty;
        triangle.materialType =
            static_cast<std::underlying_type_t<MaterialType>>(materialType);
        triangles.push_back(triangle);
    }
}

void vkMesh::ObjMesh::readCorner(const std::string &vertex_description,
                                 glm::vec3 &cornerX, glm::vec3 &normalX) {

    // NOTE: might be useful later
    // if (history.contains(vertex_description)) {
    //     indices.push_back(history[vertex_description]);
    //     return;
    // }
    // uint32_t index = static_cast<uint32_t>(history.size());
    // history.insert({vertex_description, index});
    // indices.push_back(index);

    std::vector<std::string> v_vt_vn = split(vertex_description, "/");
    glm::vec3 vertex = v[std::stol(v_vt_vn[0]) - 1];
    cornerX = glm::vec3(vertex.x, vertex.y, vertex.z);

    // glm::vec3 vt = vt[std::stol(v_vt_vn[1]) - 1];

    glm::vec3 normal = vn[std::stol(v_vt_vn[2]) - 1];
    normalX = glm::vec3(normal.x, normal.y, normal.z);

    // NOTE: might be useful later
    // vertices.push_back(vertex[0]);
    // vertices.push_back(vertex[1]);
    // vertices.push_back(vertex[2]);

    // // color
    // vertices.push_back(albedo.r);
    // vertices.push_back(albedo.g);
    // vertices.push_back(albedo.b);

    // // texCoord
    // glm::vec2 texcoord = glm::vec2(0.0f, 0.0f);
    // if (v_vt_vn.size() == 3 && v_vt_vn[1].size() > 0) {
    //     texcoord = vt[std::stol(v_vt_vn[1]) - 1];
    // }
    // vertices.push_back(texcoord[0]);
    // vertices.push_back(texcoord[1]);

    // // normal
    // glm::vec3 normal = vn[std::stol(v_vt_vn[2]) - 1];
    // vertices.push_back(normal[0]);
    // vertices.push_back(normal[1]);
    // vertices.push_back(normal[2]);
}