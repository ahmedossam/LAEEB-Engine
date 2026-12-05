#include "Quad.h"
#include "Shader.h"
#include "engine/platform/Input.h"
#include <GLFW/glfw3.h>
#include <gtc/matrix_transform.hpp>
#include <cstddef>

Quad::Quad() {
    m_position = glm::vec3(0.0f, 0.0f, 0.0f); m_scale = glm::vec3(1.0f, 1.0f, 1.0f);
    float vertices[] = { -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 1.0f, 1.0f };
    GLuint indices[] = { 0, 1, 2, 2, 3, 0 };
    m_buffer.Create(4);
    m_buffer.FillVBO(Buffer::VBOType::VERTEX, vertices, 20 * sizeof(float), GL_STATIC_DRAW);
    m_buffer.FillVBO(Buffer::VBOType::INDEX, indices, 6 * sizeof(GLuint), GL_STATIC_DRAW);
    m_buffer.LinkAttribute(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), 0);
    m_buffer.LinkAttribute(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
}
Quad::~Quad() { m_buffer.Destroy(); }
void Quad::Update() {
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_W)) m_position.y += 0.01f;
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_S)) m_position.y -= 0.01f;
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_A)) m_position.x -= 0.01f;
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_D)) m_position.x += 0.01f;
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_Q)) { m_scale.x += 0.01f; m_scale.y += 0.01f; }
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_E)) { m_scale.x -= 0.01f; m_scale.y -= 0.01f; if (m_scale.x < 0.1f) m_scale.x = 0.1f; if (m_scale.y < 0.1f) m_scale.y = 0.1f; }
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_R)) m_rotation += 0.05f;
    if (LAEEB::Input::IsKeyPressed(GLFW_KEY_F)) m_rotation -= 0.05f;

    m_modelMatrix = glm::mat4(1.0f);
    m_modelMatrix = glm::translate(m_modelMatrix, m_position);
    m_modelMatrix = glm::rotate(m_modelMatrix, m_rotation, glm::vec3(0.0f, 0.0f, 1.0f));
    m_modelMatrix = glm::scale(m_modelMatrix, m_scale);
}
void Quad::Render() {
    Shader* myShader = Shader::instance();
    myShader->UseProgram("main");
    myShader->sendUniformData("model", m_modelMatrix);
    myShader->sendUniformData("islit", (int)0);
    m_buffer.DrawElements(GL_TRIANGLES, 6);
}
void Quad::SetPosition(float x, float y) { m_position = {x, y, 0.0f}; }
void Quad::SetScale(float x, float y) { m_scale = {x, y, 1.0f}; }
void Quad::SetRotation(float angle) { m_rotation = angle; }
void Quad::Move(float dx, float dy) { m_position.x += dx; m_position.y += dy; }
