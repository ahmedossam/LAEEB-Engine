#include "Camera.h"
#include <algorithm>
#include <cmath>
#include <gtc/matrix_transform.hpp>
#include "Shader.h"
#include "engine/platform/Input.h"
#include <GLFW/glfw3.h>

Camera::Camera()
    : m_viewMatrix(1.0f), m_projectionMatrix(1.0f),
      m_position(0.0f, 1.0f, 5.0f), m_target(0.0f, 0.0f, -1.0f), m_up(0.0f, 1.0f, 0.0f)
{
}

void Camera::Update(float deltaTime)
{
    
    const float velocity = m_moveSpeed * std::min(deltaTime, 0.1f);
    const glm::vec3 right = glm::normalize(glm::cross(m_target, m_up));

    if (deltaTime >= 0.0f)
    {
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_W)) m_position += m_target * velocity;
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_S)) m_position -= m_target * velocity;
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_A)) m_position -= right * velocity;
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_D)) m_position += right * velocity;
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_Q)) m_position -= m_up * velocity;
        if (LAEEB::Input::IsKeyPressed(GLFW_KEY_E)) m_position += m_up * velocity;
    }

    if (deltaTime >= 0.0f && LAEEB::Input::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT))
    {
        m_yaw += 0.0f * m_mouseSensitivity;
        m_pitch -= 0.0f * m_mouseSensitivity;
        m_pitch = std::max(-89.0f, std::min(89.0f, m_pitch));
        const float yaw = glm::radians(m_yaw);
        const float pitch = glm::radians(m_pitch);
        m_target = glm::normalize(glm::vec3(std::cos(yaw) * std::cos(pitch), std::sin(pitch),
                                            std::sin(yaw) * std::cos(pitch)));
    }

    m_viewMatrix = glm::lookAt(m_position, m_position + m_target, m_up);
    Shader::instance()->sendUniformData("view", m_viewMatrix);
}

void Camera::SetViewportSize(int width, int height)
{
    if (width > 0 && height > 0)
        m_aspectRatio = static_cast<float>(width) / static_cast<float>(height);
    SetProjection(m_projection);
}

void Camera::SetProjection(Projection projection)
{
    m_projection = projection;
    if (projection == Projection::Perspective)
        m_projectionMatrix = glm::perspective(glm::radians(45.0f), m_aspectRatio, 0.05f, 1000.0f);
    else
    {
        constexpr float halfHeight = 5.0f;
        m_projectionMatrix = glm::ortho(-halfHeight * m_aspectRatio, halfHeight * m_aspectRatio,
                                        -halfHeight, halfHeight, 0.05f, 1000.0f);
    }
    Shader::instance()->sendUniformData("projection", m_projectionMatrix);
}

Camera::Projection Camera::GetProjection() const { return m_projection; }
void Camera::Set3DProjectionMatrix() { SetProjection(Projection::Perspective); }
glm::vec3 Camera::GetPosition() const { return m_position; }
