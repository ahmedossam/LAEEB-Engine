#include "Skybox.h"
#include "Shader.h"

Skybox::~Skybox()
{
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    Shader::instance()->DestroyProgram("skybox");
}

bool Skybox::Initialize(const std::array<std::string, 6>& faces)
{
    if (!m_cubemap.Load(faces)) return false;
    if (!Shader::instance()->BuildProgram("skybox", "Shaders/Skybox.vert", "Shaders/Skybox.frag")) return false;
    constexpr float vertices[] = {
        -1,-1,-1,  1,-1,-1,  1, 1,-1,  1, 1,-1, -1, 1,-1, -1,-1,-1,
        -1,-1, 1,  1,-1, 1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1,-1, 1,
        -1, 1, 1, -1, 1,-1, -1,-1,-1, -1,-1,-1, -1,-1, 1, -1, 1, 1,
         1, 1, 1,  1, 1,-1,  1,-1,-1,  1,-1,-1,  1,-1, 1,  1, 1, 1,
        -1,-1,-1,  1,-1,-1,  1,-1, 1,  1,-1, 1, -1,-1, 1, -1,-1,-1,
        -1, 1,-1,  1, 1,-1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1, 1,-1
    };
    glGenVertexArrays(1, &m_vao); glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao); glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glBindVertexArray(0);
    return true;
}

void Skybox::Render(const glm::mat4& view, const glm::mat4& projection)
{
    if (!m_vao || !m_cubemap.IsLoaded()) return;
    glDepthFunc(GL_LEQUAL);
    Shader* shader = Shader::instance();
    shader->UseProgram("skybox");
    shader->sendUniformData("view", glm::mat4(glm::mat3(view)));
    shader->sendUniformData("projection", projection);
    shader->sendUniformData("skybox", static_cast<GLint>(0));
    m_cubemap.Bind();
    glBindVertexArray(m_vao); glDrawArrays(GL_TRIANGLES, 0, 36); glBindVertexArray(0);
    glDepthFunc(GL_LESS);
    shader->UseProgram("main");
}
