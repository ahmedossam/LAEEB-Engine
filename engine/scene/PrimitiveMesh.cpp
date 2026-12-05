#include "PrimitiveMesh.h"

#include <cmath>
#include <array>

namespace LAEEB {

namespace {
    constexpr float kPi = 3.14159265358979323846f;
}

// ---------------------------------------------------------------------------
// Cube
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateCube() {
    // 6 faces x 4 vertices = 24 unique vertices (split for correct normals)
    // clang-format off
    static const std::array<Vertex, 24> verts = {{
        // Front  (+Z)
        {{ -0.5f, -0.5f,  0.5f }, {  0,  0,  1 }, { 0, 1 }},
        {{  0.5f, -0.5f,  0.5f }, {  0,  0,  1 }, { 1, 1 }},
        {{  0.5f,  0.5f,  0.5f }, {  0,  0,  1 }, { 1, 0 }},
        {{ -0.5f,  0.5f,  0.5f }, {  0,  0,  1 }, { 0, 0 }},
        // Back   (-Z)
        {{  0.5f, -0.5f, -0.5f }, {  0,  0, -1 }, { 0, 1 }},
        {{ -0.5f, -0.5f, -0.5f }, {  0,  0, -1 }, { 1, 1 }},
        {{ -0.5f,  0.5f, -0.5f }, {  0,  0, -1 }, { 1, 0 }},
        {{  0.5f,  0.5f, -0.5f }, {  0,  0, -1 }, { 0, 0 }},
        // Left   (-X)
        {{ -0.5f, -0.5f, -0.5f }, { -1,  0,  0 }, { 0, 1 }},
        {{ -0.5f, -0.5f,  0.5f }, { -1,  0,  0 }, { 1, 1 }},
        {{ -0.5f,  0.5f,  0.5f }, { -1,  0,  0 }, { 1, 0 }},
        {{ -0.5f,  0.5f, -0.5f }, { -1,  0,  0 }, { 0, 0 }},
        // Right  (+X)
        {{  0.5f, -0.5f,  0.5f }, {  1,  0,  0 }, { 0, 1 }},
        {{  0.5f, -0.5f, -0.5f }, {  1,  0,  0 }, { 1, 1 }},
        {{  0.5f,  0.5f, -0.5f }, {  1,  0,  0 }, { 1, 0 }},
        {{  0.5f,  0.5f,  0.5f }, {  1,  0,  0 }, { 0, 0 }},
        // Top    (+Y)
        {{ -0.5f,  0.5f,  0.5f }, {  0,  1,  0 }, { 0, 1 }},
        {{  0.5f,  0.5f,  0.5f }, {  0,  1,  0 }, { 1, 1 }},
        {{  0.5f,  0.5f, -0.5f }, {  0,  1,  0 }, { 1, 0 }},
        {{ -0.5f,  0.5f, -0.5f }, {  0,  1,  0 }, { 0, 0 }},
        // Bottom (-Y)
        {{ -0.5f, -0.5f, -0.5f }, {  0, -1,  0 }, { 0, 1 }},
        {{  0.5f, -0.5f, -0.5f }, {  0, -1,  0 }, { 1, 1 }},
        {{  0.5f, -0.5f,  0.5f }, {  0, -1,  0 }, { 1, 0 }},
        {{ -0.5f, -0.5f,  0.5f }, {  0, -1,  0 }, { 0, 0 }},
    }};
    // 6 faces x 2 triangles x 3 indices = 36
    static const std::array<uint32_t, 36> idx = {{
        0,1,2, 2,3,0,   4,5,6, 6,7,4,
        8,9,10,10,11,8, 12,13,14,14,15,12,
        16,17,18,18,19,16, 20,21,22,22,23,20
    }};
    // clang-format on

    MeshData data;
    data.Vertices.assign(verts.begin(), verts.end());
    data.Indices.assign(idx.begin(), idx.end());
    return data;
}

// ---------------------------------------------------------------------------
// Sphere
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateSphere(uint32_t stacks, uint32_t slices) {
    MeshData data;

    const float pi = kPi;

    for (uint32_t i = 0; i <= stacks; ++i) {
        float phi = pi * static_cast<float>(i) / static_cast<float>(stacks); // 0 .. pi
        float y   = std::cos(phi);
        float r   = std::sin(phi);

        for (uint32_t j = 0; j <= slices; ++j) {
            float theta = 2.0f * pi * static_cast<float>(j) / static_cast<float>(slices);
            float x     = r * std::cos(theta);
            float z     = r * std::sin(theta);

            Vertex v;
            v.Position = { x * 0.5f, y * 0.5f, z * 0.5f };
            v.Normal   = { x, y, z };
            v.UV       = { static_cast<float>(j) / static_cast<float>(slices),
                           static_cast<float>(i) / static_cast<float>(stacks) };
            data.Vertices.push_back(v);
        }
    }

    for (uint32_t i = 0; i < stacks; ++i) {
        for (uint32_t j = 0; j < slices; ++j) {
            uint32_t a = i * (slices + 1) + j;
            uint32_t b = a + slices + 1;
            data.Indices.push_back(a);
            data.Indices.push_back(b);
            data.Indices.push_back(a + 1);
            data.Indices.push_back(b);
            data.Indices.push_back(b + 1);
            data.Indices.push_back(a + 1);
        }
    }

    return data;
}

// ---------------------------------------------------------------------------
// Grid (XZ plane)
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateGrid(float extent, uint32_t divisions) {
    MeshData data;
    if (divisions == 0 || extent <= 0.0f) return data;
    float step = (extent * 2.0f) / static_cast<float>(divisions);

    // Thin triangle strips match the scene pipeline's triangle-list topology.
    auto strip = [&](glm::vec3 a, glm::vec3 b, glm::vec3 width) {
        uint32_t base = static_cast<uint32_t>(data.Vertices.size());
        for (auto pos : {a - width, a + width, b + width, b - width}) {
            Vertex v;
            v.Position = pos;
            v.Normal = {0, 1, 0};
            v.UV = {0, 0};
            data.Vertices.push_back(v);
        }
        for (uint32_t index : {0u, 1u, 2u, 0u, 2u, 3u}) data.Indices.push_back(base + index);
    };

    for (uint32_t i = 0; i <= divisions; ++i) {
        float t = -extent + static_cast<float>(i) * step;

        strip({-extent, 0, t}, {extent, 0, t}, {0, 0, step * 0.012f});
        strip({t, 0, -extent}, {t, 0, extent}, {step * 0.012f, 0, 0});
    }

    return data;
}

// ---------------------------------------------------------------------------
// Cylinder (radius = 0.5, height = 1.0)
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateCylinder(uint32_t segments) {
    MeshData data;
    segments = std::max(segments, 6u);
    const float r = 0.5f;
    const float halfH = 0.5f;

    // Side wall
    uint32_t sideBase = 0;
    for (uint32_t i = 0; i <= segments; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(segments);
        float a = u * 2.0f * kPi;
        float cx = std::cos(a);
        float sz = std::sin(a);
        glm::vec3 n{ cx, 0.0f, sz };

        data.Vertices.push_back({ { cx * r, -halfH, sz * r }, n, { u, 1.0f } });
        data.Vertices.push_back({ { cx * r,  halfH, sz * r }, n, { u, 0.0f } });
    }
    for (uint32_t i = 0; i < segments; ++i) {
        uint32_t b = sideBase + i * 2;
        data.Indices.push_back(b);     data.Indices.push_back(b + 1); data.Indices.push_back(b + 2);
        data.Indices.push_back(b + 2); data.Indices.push_back(b + 1); data.Indices.push_back(b + 3);
    }

    // Top & bottom caps
    auto addCap = [&](float y, float ny) {
        uint32_t centerIdx = static_cast<uint32_t>(data.Vertices.size());
        data.Vertices.push_back({ { 0.0f, y, 0.0f }, { 0.0f, ny, 0.0f }, { 0.5f, 0.5f } });
        for (uint32_t i = 0; i <= segments; ++i) {
            float a = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * kPi;
            float cx = std::cos(a), sz = std::sin(a);
            data.Vertices.push_back({ { cx * r, y, sz * r }, { 0.0f, ny, 0.0f }, { cx * 0.5f + 0.5f, sz * 0.5f + 0.5f } });
        }
        for (uint32_t i = 0; i < segments; ++i) {
            if (ny > 0.0f) {
                data.Indices.push_back(centerIdx);
                data.Indices.push_back(centerIdx + 1 + i + 1);
                data.Indices.push_back(centerIdx + 1 + i);
            } else {
                data.Indices.push_back(centerIdx);
                data.Indices.push_back(centerIdx + 1 + i);
                data.Indices.push_back(centerIdx + 1 + i + 1);
            }
        }
    };
    addCap( halfH,  1.0f);
    addCap(-halfH, -1.0f);
    return data;
}

// ---------------------------------------------------------------------------
// Cone (base radius = 0.5, height = 1.0)
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateCone(uint32_t segments) {
    MeshData data;
    segments = std::max(segments, 6u);
    const float r = 0.5f;
    const float halfH = 0.5f;
    const float slopeY = r / std::sqrt(r * r + 1.0f);
    const float slopeXZ = 1.0f / std::sqrt(r * r + 1.0f);

    // Side faces
    for (uint32_t i = 0; i <= segments; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(segments);
        float a = u * 2.0f * kPi;
        float cx = std::cos(a), sz = std::sin(a);
        glm::vec3 n = glm::normalize(glm::vec3(cx * slopeXZ, slopeY, sz * slopeXZ));

        data.Vertices.push_back({ { cx * r, -halfH, sz * r }, n, { u, 1.0f } });
        data.Vertices.push_back({ { 0.0f,    halfH, 0.0f   }, n, { u, 0.0f } });
    }
    for (uint32_t i = 0; i < segments; ++i) {
        uint32_t b = i * 2;
        data.Indices.push_back(b);
        data.Indices.push_back(b + 1);
        data.Indices.push_back(b + 2);
    }

    // Bottom cap
    uint32_t centerIdx = static_cast<uint32_t>(data.Vertices.size());
    data.Vertices.push_back({ { 0.0f, -halfH, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.5f, 0.5f } });
    for (uint32_t i = 0; i <= segments; ++i) {
        float a = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * kPi;
        float cx = std::cos(a), sz = std::sin(a);
        data.Vertices.push_back({ { cx * r, -halfH, sz * r }, { 0.0f, -1.0f, 0.0f }, { cx * 0.5f + 0.5f, sz * 0.5f + 0.5f } });
    }
    for (uint32_t i = 0; i < segments; ++i) {
        data.Indices.push_back(centerIdx);
        data.Indices.push_back(centerIdx + 1 + i);
        data.Indices.push_back(centerIdx + 1 + i + 1);
    }
    return data;
}

// ---------------------------------------------------------------------------
// Torus (majorRadius, minorRadius)
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateTorus(uint32_t majorSegments, uint32_t minorSegments,
                                    float majorRadius, float minorRadius) {
    MeshData data;
    majorSegments = std::max(majorSegments, 8u);
    minorSegments = std::max(minorSegments, 6u);

    for (uint32_t i = 0; i <= majorSegments; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(majorSegments);
        float theta = u * 2.0f * kPi;
        float ct = std::cos(theta), st = std::sin(theta);

        for (uint32_t j = 0; j <= minorSegments; ++j) {
            float v = static_cast<float>(j) / static_cast<float>(minorSegments);
            float phi = v * 2.0f * kPi;
            float cp = std::cos(phi), sp = std::sin(phi);

            float ring = majorRadius + minorRadius * cp;
            glm::vec3 pos{ ring * ct, minorRadius * sp, ring * st };
            glm::vec3 norm{ cp * ct, sp, cp * st };
            data.Vertices.push_back({ pos, glm::normalize(norm), { u, v } });
        }
    }

    uint32_t stride = minorSegments + 1;
    for (uint32_t i = 0; i < majorSegments; ++i) {
        for (uint32_t j = 0; j < minorSegments; ++j) {
            uint32_t a = i * stride + j;
            uint32_t b = (i + 1) * stride + j;
            data.Indices.push_back(a);     data.Indices.push_back(b);     data.Indices.push_back(a + 1);
            data.Indices.push_back(b);     data.Indices.push_back(b + 1); data.Indices.push_back(a + 1);
        }
    }
    return data;
}

// ---------------------------------------------------------------------------
// Capsule (radius + halfHeight)
// ---------------------------------------------------------------------------
MeshData PrimitiveMesh::CreateCapsule(uint32_t stacks, uint32_t slices,
                                      float radius, float halfHeight) {
    MeshData data;
    stacks = std::max(stacks, 4u);
    slices = std::max(slices, 8u);
    uint32_t totalRings = stacks * 2 + 1;

    for (uint32_t r = 0; r <= totalRings; ++r) {
        float yOffset = 0.0f;
        float phi = 0.0f;
        if (r <= stacks) {
            // Top hemisphere (0 .. pi/2)
            phi = (0.5f * kPi) * (static_cast<float>(r) / static_cast<float>(stacks));
            yOffset = halfHeight;
        } else {
            // Bottom hemisphere (pi/2 .. pi)
            phi = (0.5f * kPi) + (0.5f * kPi) * (static_cast<float>(r - stacks - 1) / static_cast<float>(stacks));
            yOffset = -halfHeight;
        }

        float sinP = std::sin(phi);
        float cosP = std::cos(phi);
        float vCoord = static_cast<float>(r) / static_cast<float>(totalRings);

        for (uint32_t s = 0; s <= slices; ++s) {
            float uCoord = static_cast<float>(s) / static_cast<float>(slices);
            float theta  = uCoord * 2.0f * kPi;
            float x = sinP * std::cos(theta);
            float z = sinP * std::sin(theta);

            glm::vec3 normal{ x, cosP, z };
            glm::vec3 pos{ x * radius, cosP * radius + yOffset, z * radius };
            data.Vertices.push_back({ pos, glm::normalize(normal), { uCoord, vCoord } });
        }
    }

    uint32_t stride = slices + 1;
    for (uint32_t r = 0; r < totalRings; ++r) {
        for (uint32_t s = 0; s < slices; ++s) {
            uint32_t a = r * stride + s;
            uint32_t b = (r + 1) * stride + s;
            data.Indices.push_back(a);     data.Indices.push_back(b);     data.Indices.push_back(a + 1);
            data.Indices.push_back(b);     data.Indices.push_back(b + 1); data.Indices.push_back(a + 1);
        }
    }
    return data;
}

} // namespace LAEEB
