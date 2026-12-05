#include "Mesh.h"
#include "Shader.h"
#include <cstddef>   // offsetof

Mesh::Mesh(const std::vector<Vertex>& vertices,
           const std::vector<GLuint>& indices,
           const std::string&         texturePath)
    : m_hasTexture(false),
      m_indexCount(static_cast<GLsizei>(indices.size()))
{
    m_buffer.Create(static_cast<GLsizei>(vertices.size()));

    m_buffer.FillVBO(Buffer::VBOType::VERTEX,
                     vertices.data(),
                     vertices.size() * sizeof(Vertex),
                     GL_STATIC_DRAW);

    m_buffer.FillVBO(Buffer::VBOType::INDEX,
                     indices.data(),
                     indices.size() * sizeof(GLuint),
                     GL_STATIC_DRAW);

    // Attribute indices match layout(location = N) in Main.vert
    m_buffer.LinkAttribute(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    m_buffer.LinkAttribute(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
    m_buffer.LinkAttribute(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    m_buffer.LinkAttribute(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    if (!texturePath.empty())
        m_hasTexture = m_texture.LoadTextureFromFile(texturePath);
}

void Mesh::Render()
{
    Shader* myShader = Shader::instance();

    if (m_hasTexture)
    {
        glActiveTexture(GL_TEXTURE0);
        m_texture.Bind();
        myShader->sendUniformData("myTexture",  (GLint)0);
        myShader->sendUniformData("istextured", (GLint)1);
    }
    else
    {
        myShader->sendUniformData("istextured", (GLint)0);
    }

    m_buffer.DrawElements(GL_TRIANGLES, m_indexCount);
    m_texture.Unbind();
}
