#ifndef SKYBOX_H
#define SKYBOX_H

#include <array>
#include <string>
#include <glm.hpp>
#include "Cubemap.h"

class Skybox
{
public:
    Skybox() = default;
    ~Skybox();
    bool Initialize(const std::array<std::string, 6>& faces);
    void Render(const glm::mat4& view, const glm::mat4& projection);
private:
    Cubemap m_cubemap;
    GLuint m_vao = 0, m_vbo = 0;
};

#endif
