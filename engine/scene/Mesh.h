#ifndef MESH_H
#define MESH_H

#include <vector>
#include <string>
#include "glad.h"
#include "Buffer.h"
#include "Vertex.h"
#include "texture.h"

// A single drawable surface — owns GPU buffers and an optional texture.
// Mesh is movable but not copyable (it owns OpenGL handles).
class Mesh
{
public:
    Mesh(const std::vector<Vertex>& vertices,
         const std::vector<GLuint>& indices,
         const std::string&         texturePath);

    // Movable so Model can store meshes in a std::vector
    Mesh(Mesh&&)            noexcept = default;
    Mesh& operator=(Mesh&&) noexcept = default;

    // No copying
    Mesh(const Mesh&)            = delete;
    Mesh& operator=(const Mesh&) = delete;

    ~Mesh() = default;

    void Render();

private:
    Buffer  m_buffer;
    Texture m_texture;
    bool    m_hasTexture = false;
    GLsizei m_indexCount = 0;
};

#endif // MESH_H
