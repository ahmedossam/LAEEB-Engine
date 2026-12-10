#pragma once

#include <glm.hpp>
#include <gtc/matrix_transform.hpp>

namespace LAEEB {

/// Simple spherical-coordinate orbit camera.
/// Subscribe to mouse events and call the On* methods each frame.
class OrbitCamera {
public:
    OrbitCamera();

    // Input handlers — call from EventBus subscribers
    void OnMouseButton(int button, bool pressed);
    void OnMouseMove(float x, float y);
    void OnMouseScroll(float yOffset);

    // Returns the view matrix for the current orbit state
    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float aspectRatio) const;

    // Accessors
    glm::vec3 GetPosition() const;
    float GetFOV() const { return m_FOV; }
    float GetDistance() const { return m_Distance; }
    float GetYaw() const { return m_Yaw; }
    float GetPitch() const { return m_Pitch; }
    void  SetFOV(float fov) { m_FOV = fov; }
    void  SetTarget(const glm::vec3& t) { m_Target = t; }
    void  SetDistance(float d) { m_Distance = d; }
    void  SetFlipY(bool flipY) { m_FlipY = flipY; }
    void  FocusOn(const glm::vec3& target, float distance = 5.0f) { m_Target = target; m_Distance = distance; }
    void  FlyMove(float forward, float right, float up, float dt);
    void  Reset() { m_Target = { 0.0f, 0.5f, 0.0f }; m_Distance = 7.0f; m_Yaw = 35.0f; m_Pitch = 22.0f; }

private:
    glm::vec3 m_Target   { 0.0f, 0.0f, 0.0f };
    float     m_Distance { 5.0f };
    float     m_Yaw      { 45.0f };   // degrees
    float     m_Pitch    { 20.0f };   // degrees
    float     m_FOV      { 60.0f };
    bool      m_FlipY    { false };   // true for Vulkan NDC, false for DirectX 11 / OpenGL

    // Mouse drag state
    bool  m_LeftDragging   { false };
    bool  m_MiddleDragging { false };
    float m_LastX { 0.0f };
    float m_LastY { 0.0f };
    bool  m_FirstMove { true };

    static constexpr int   GLFW_MOUSE_BUTTON_LEFT   = 0;
    static constexpr int   GLFW_MOUSE_BUTTON_MIDDLE = 2;
    static constexpr float kRotateSensitivity = 0.4f;
    static constexpr float kPanSensitivity    = 0.005f;
    static constexpr float kZoomSensitivity   = 0.3f;
    static constexpr float kMinDistance       = 0.5f;
    static constexpr float kMaxDistance       = 200.0f;
    static constexpr float kMinPitch          = -89.0f;
    static constexpr float kMaxPitch          =  89.0f;
};

} // namespace LAEEB
