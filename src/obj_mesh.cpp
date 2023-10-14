#include "obj_mesh.h"

void vkMesh::ObjMesh::load(const char *objFilepath, const char *mtlFilepath,
                           glm::mat4 preTransform) {

    this->preTransform = preTransform;

    std::ifstream file;
    file.open(mtlFilepath);

    std::string line;
    std::string materialName;
    std::vector<std::string> words;

    while (std::getline(file, line)) {

        words = split(line, " ");

        if (!words[0].compare("newmtl")) {
            materialName = words[1];
        }
        if (!words[0].compare("Kd")) {
            brushColor = glm::vec3(std::stof(words[1]), std::stof(words[2]),
                                   std::stof(words[3]));
            colors.insert({materialName, brushColor});
        }
    }
    file.close();

    file.open(objFilepath);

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
        if (!words[0].compare("usemtl")) {
            if (colors.contains(words[1])) {
                brushColor = colors[words[1]];
            } else {
                brushColor = glm::vec3(1.0f);
            }
        }
        if (!words[0].compare("f")) {
            readFaceData(words);
        }
    }

    file.close();
}

void vkMesh::ObjMesh::readVertexData(const std::vector<std::string> &words) {
    glm::vec4 new_vertex = glm::vec4(std::stof(words[1]), std::stof(words[2]),
                                     std::stof(words[3]), 1.0f);
    glm::vec3 transformed_vertex = glm::vec3(preTransform * new_vertex);
    v.push_back(transformed_vertex);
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
        readCorner(words[1]);
        readCorner(words[2 + i]);
        readCorner(words[3 + i]);
    }
}

void vkMesh::ObjMesh::readCorner(const std::string &vertex_description) {

    if (history.contains(vertex_description)) {
        indices.push_back(history[vertex_description]);
        return;
    }

    uint32_t index = static_cast<uint32_t>(history.size());
    history.insert({vertex_description, index});
    indices.push_back(index);

    std::vector<std::string> v_vt_vn = split(vertex_description, "/");

    // position
    glm::vec3 pos = v[std::stol(v_vt_vn[0]) - 1];
    vertices.push_back(pos[0]);
    vertices.push_back(pos[1]);
    vertices.push_back(pos[2]);

    // color
    vertices.push_back(brushColor.r);
    vertices.push_back(brushColor.g);
    vertices.push_back(brushColor.b);

    // texCoord
    glm::vec2 texcoord = glm::vec2(0.0f, 0.0f);
    if (v_vt_vn.size() == 3 && v_vt_vn[1].size() > 0) {
        texcoord = vt[std::stol(v_vt_vn[1]) - 1];
    }
    vertices.push_back(texcoord[0]);
    vertices.push_back(texcoord[1]);

    // normal
    glm::vec3 normal = vn[std::stol(v_vt_vn[2]) - 1];
    vertices.push_back(normal[0]);
    vertices.push_back(normal[1]);
    vertices.push_back(normal[2]);
}