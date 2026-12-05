#ifndef CAMERA_H
#define CAMERA_H
#include <glm.hpp>
#include "glad.h"

class Camera
{
public:
    enum class Projection { Perspective, Orthographic };

    Camera();

    void Update(float deltaTime);
    void SetViewportSize(int width, int height);
    void SetProjection(Projection projection);
    Projection GetProjection() const;
    void Set3DProjectionMatrix(); // compatibility alias

    glm::vec3 GetPosition() const;
    const glm::mat4& GetViewMatrix() const { return m_viewMatrix; }
    const glm::mat4& GetProjectionMatrix() const { return m_projectionMatrix; }

private:
    glm::mat4 m_viewMatrix;
    glm::mat4 m_projectionMatrix;
    glm::vec3 m_position;
    glm::vec3 m_target;  // look direction (not a point)
    glm::vec3 m_up;
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    float m_moveSpeed = 5.0f;
    float m_mouseSensitivity = 0.12f;
    float m_aspectRatio = 16.0f / 9.0f;
    Projection m_projection = Projection::Perspective;
};

#endif
