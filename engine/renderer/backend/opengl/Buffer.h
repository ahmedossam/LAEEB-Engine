#ifndef BUFFER_H
#define BUFFER_H
#include "glad.h"

class Buffer
{
public:
    enum class VBOType
    {
        VERTEX,
        INDEX
    };

    Buffer();
    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;
    ~Buffer();

    // No copying — each Buffer owns its GL handles
    Buffer(const Buffer&)            = delete;
    Buffer& operator=(const Buffer&) = delete;

    // Create VAO + VBO + EBO
    void Create(GLsizei vertexCount);

    // Fill a buffer with data
    void FillVBO(VBOType type, const void* data, GLsizeiptr size, GLenum usage);

    // Link a vertex attribute (interleaved layout)
    void LinkAttribute(GLuint index,
                       GLint  componentCount,
                       GLenum type,
                       GLboolean normalized,
                       GLsizei   stride,
                       const void* offset);

    void DrawArrays(GLenum mode, GLsizei vertexCount);
    void DrawElements(GLenum mode, GLsizei indexCount);

    void Destroy();

private:
    GLuint  m_VAO         = 0;
    GLuint  m_VBO         = 0;
    GLuint  m_EBO         = 0;
    GLsizei m_vertexCount = 0;
};

#endif // BUFFER_H
