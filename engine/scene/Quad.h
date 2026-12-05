#pragma once
#include "glad.h"
#include "Buffer.h"
#include "Vertex.h"
#include "texture.h"
#include <glm.hpp>

class Quad
{
public:
    Quad();
    ~Quad();

    void Update();
    void Render();

    void SetPosition(float x, float y);
    void SetScale(float x, float y);
    void SetRotation(float angle);
    void Move(float dx, float dy);

private:
    Buffer  m_buffer;
    Texture m_texture;

    glm::vec3 m_position;
    glm::vec3 m_scale;
    float     m_rotation;
    glm::mat4 m_modelMatrix;

    glm::vec3 m_ambientColor;
    glm::vec3 m_diffuseColor;
    glm::vec3 m_specularColor;
    float     m_shininess;
};
