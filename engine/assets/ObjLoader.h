#pragma once

#include "engine/scene/PrimitiveMesh.h"
#include <filesystem>
#include <string>

namespace LAEEB {

    /// Zero-dependency Wavefront .OBJ 3D mesh loader (positions, normals, UVs, auto-triangulation of quads/n-gons).
    class ObjLoader {
    public:
        static bool Load(const std::filesystem::path& path, MeshData& outMesh, std::string* outError = nullptr);
    };

} // namespace LAEEB
