#include "ObjLoader.h"
#include "engine/core/Log.h"

#include <fstream>
#include <sstream>
#include <vector>

namespace LAEEB {

    bool ObjLoader::Load(const std::filesystem::path& path, MeshData& outMesh, std::string* outError) {
        std::ifstream in(path);
        if (!in.is_open()) {
            if (outError) *outError = "Could not open OBJ file: " + path.string();
            return false;
        }

        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::vector<glm::vec2> uvs;
        outMesh.Vertices.clear();
        outMesh.Indices.clear();

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            std::string prefix;
            ss >> prefix;

            if (prefix == "v") {
                glm::vec3 p{ 0.0f };
                ss >> p.x >> p.y >> p.z;
                positions.push_back(p);
            } else if (prefix == "vn") {
                glm::vec3 n{ 0.0f, 1.0f, 0.0f };
                ss >> n.x >> n.y >> n.z;
                normals.push_back(n);
            } else if (prefix == "vt") {
                glm::vec2 uv{ 0.0f };
                ss >> uv.x >> uv.y;
                uvs.push_back(uv);
            } else if (prefix == "f") {
                std::vector<Vertex> faceVerts;
                std::string token;
                while (ss >> token) {
                    int vi = 0, ti = 0, ni = 0;
                    size_t s1 = token.find('/');
                    if (s1 == std::string::npos) {
                        vi = std::stoi(token);
                    } else {
                        vi = std::stoi(token.substr(0, s1));
                        size_t s2 = token.find('/', s1 + 1);
                        if (s2 == std::string::npos) {
                            if (s1 + 1 < token.size()) ti = std::stoi(token.substr(s1 + 1));
                        } else {
                            if (s2 > s1 + 1) ti = std::stoi(token.substr(s1 + 1, s2 - s1 - 1));
                            if (s2 + 1 < token.size()) ni = std::stoi(token.substr(s2 + 1));
                        }
                    }

                    auto resolveIdx = [](int idx, size_t count) -> int {
                        if (idx > 0) return idx - 1;
                        if (idx < 0) return static_cast<int>(count) + idx;
                        return -1;
                    };

                    Vertex v{};
                    v.Normal = { 0.0f, 1.0f, 0.0f };
                    int pi = resolveIdx(vi, positions.size());
                    int uvi = resolveIdx(ti, uvs.size());
                    int nri = resolveIdx(ni, normals.size());
                    if (pi >= 0 && pi < static_cast<int>(positions.size())) v.Position = positions[pi];
                    if (uvi >= 0 && uvi < static_cast<int>(uvs.size()))     v.UV       = uvs[uvi];
                    if (nri >= 0 && nri < static_cast<int>(normals.size())) v.Normal   = normals[nri];
                    faceVerts.push_back(v);
                }

                // Fan-triangulate triangles, quads, and n-gons
                if (faceVerts.size() >= 3) {
                    // Compute flat normal fallback if file had no normals
                    bool missingNormals = normals.empty();
                    glm::vec3 flatN{ 0.0f, 1.0f, 0.0f };
                    if (missingNormals) {
                        glm::vec3 e1 = faceVerts[1].Position - faceVerts[0].Position;
                        glm::vec3 e2 = faceVerts[2].Position - faceVerts[0].Position;
                        glm::vec3 cr = glm::cross(e1, e2);
                        if (glm::length(cr) > 1e-6f) flatN = glm::normalize(cr);
                    }

                    uint32_t base = static_cast<uint32_t>(outMesh.Vertices.size());
                    for (auto& fv : faceVerts) {
                        if (missingNormals) fv.Normal = flatN;
                        outMesh.Vertices.push_back(fv);
                    }
                    for (size_t i = 1; i + 1 < faceVerts.size(); ++i) {
                        outMesh.Indices.push_back(base);
                        outMesh.Indices.push_back(base + static_cast<uint32_t>(i));
                        outMesh.Indices.push_back(base + static_cast<uint32_t>(i + 1));
                    }
                }
            }
        }

        if (outMesh.Vertices.empty() || outMesh.Indices.empty()) {
            if (outError) *outError = "OBJ file contained no geometry: " + path.string();
            return false;
        }

        LAEEB_LOG_INFO("ObjLoader: Loaded '", path.filename().string(), "' (",
                       outMesh.Vertices.size(), " verts, ", outMesh.Indices.size() / 3, " tris)");
        return true;
    }

} // namespace LAEEB
