#include "OrbitCamera.h"

#include <gtc/matrix_transform.hpp>
#include <glm.hpp>
#include <algorithm>
#include <cmath>

namespace LAEEB {

OrbitCamera::OrbitCamera() = default;

void OrbitCamera::OnMouseButton(int button, bool pressed) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        m_LeftDragging = pressed;
        if (pressed) m_FirstMove = true;
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE || button == 1) {
        m_MiddleDragging = pressed;
        if (pressed) m_FirstMove = true;
    }
}

void OrbitCamera::OnMouseMove(float x, float y) {
    if (!m_LeftDragging && !m_MiddleDragging) {
        m_LastX = x;
        m_LastY = y;
        return;
    }

    if (m_FirstMove) {
        m_LastX = x;
        m_LastY = y;
        m_FirstMove = false;
    }

    float dx = x - m_LastX;
    float dy = y - m_LastY;
    m_LastX = x;
    m_LastY = y;

    if (m_LeftDragging) {
        m_Yaw   += dx * kRotateSensitivity;
        m_Pitch -= dy * kRotateSensitivity;
        m_Pitch  = std::clamp(m_Pitch, kMinPitch, kMaxPitch);
    }

    if (m_MiddleDragging) {
        // Pan in camera-local right and up directions
        glm::mat4 view  = GetViewMatrix();
        glm::vec3 right = { view[0][0], view[1][0], view[2][0] };
        glm::vec3 up    = { view[0][1], view[1][1], view[2][1] };
        m_Target -= right * (dx * kPanSensitivity * m_Distance);
        m_Target += up    * (dy * kPanSensitivity * m_Distance);
    }
}

void OrbitCamera::OnMouseScroll(float yOffset) {
    m_Distance -= yOffset * kZoomSensitivity * std::max(m_Distance * 0.1f, 0.1f);
    m_Distance  = std::clamp(m_Distance, kMinDistance, kMaxDistance);
}

void OrbitCamera::FlyMove(float forward, float right, float up, float dt) {
    glm::mat4 view = GetViewMatrix();
    glm::vec3 camRight   {  view[0][0],  view[1][0],  view[2][0] };
    glm::vec3 camUp      {  view[0][1],  view[1][1],  view[2][1] };
    glm::vec3 camForward { -view[0][2], -view[1][2], -view[2][2] };
    float speed = 6.0f;
    m_Target += (camForward * forward + camRight * right + camUp * up) * (speed * dt);
}

glm::vec3 OrbitCamera::GetPosition() const {
    float yawRad   = glm::radians(m_Yaw);
    float pitchRad = glm::radians(m_Pitch);
    return m_Target + glm::vec3{
        m_Distance * std::cos(pitchRad) * std::sin(yawRad),
        m_Distance * std::sin(pitchRad),
        m_Distance * std::cos(pitchRad) * std::cos(yawRad)
    };
}

glm::mat4 OrbitCamera::GetViewMatrix() const {
    return glm::lookAt(GetPosition(), m_Target, glm::vec3{0.0f, 1.0f, 0.0f});
}

glm::mat4 OrbitCamera::GetProjectionMatrix(float aspectRatio) const {
    glm::mat4 projection = glm::perspectiveRH_ZO(glm::radians(m_FOV), aspectRatio, 0.05f, 1000.0f);
    if (m_FlipY) {
        projection[1][1] *= -1.0f;
    }
    return projection;
}

} // namespace LAEEB
