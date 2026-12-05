#pragma once

#include <vector>
#include <cstdint>

// GLM
#include <glm.hpp>

namespace LAEEB {

    struct Vertex {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 UV;
    };

    struct MeshData {
        std::vector<Vertex>   Vertices;
        std::vector<uint32_t> Indices;
    };

    class PrimitiveMesh {
    public:
        /// Unit cube centered at origin — 24 vertices, 36 indices.
        static MeshData CreateCube();

        /// UV sphere with given stacks and slices.
        static MeshData CreateSphere(uint32_t stacks = 20, uint32_t slices = 36);

        /// Infinite grid plane — for floor grid (XZ plane, Y = 0).
        static MeshData CreateGrid(float extent = 10.0f, uint32_t divisions = 20);

        /// Unit cylinder (height = 1, radius = 0.5) centered at origin.
        static MeshData CreateCylinder(uint32_t segments = 32);

        /// Unit cone (height = 1, base radius = 0.5) centered at origin.
        static MeshData CreateCone(uint32_t segments = 32);

        /// Torus (donut) centered at origin in XZ plane.
        static MeshData CreateTorus(uint32_t majorSegments = 32, uint32_t minorSegments = 20,
                                    float majorRadius = 0.42f, float minorRadius = 0.16f);

        /// Capsule (cylinder + hemispherical caps) — ideal for character physics limbs!
        static MeshData CreateCapsule(uint32_t stacks = 10, uint32_t slices = 24,
                                      float radius = 0.25f, float halfHeight = 0.35f);
    };

} // namespace LAEEB
