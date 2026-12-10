#pragma once

namespace LAEEB { class Scene; }

#include "engine/renderer/backend/dx11/DX11OffscreenViewport.h"
#include "engine/renderer/backend/dx11/DX11SceneRenderer.h"
#include "engine/renderer/backend/dx11/DX11PyroRenderer.h"
#include "engine/renderer/backend/dx11/DX11ParticleRenderer.h"
#include "engine/simulation/HumanoidCharacter.h"
#include "engine/game/PyroArenaGame.h"
#include "engine/ecs/ECS.h"
#include "engine/scene/OrbitCamera.h"
#include <imgui.h>
#include <glm.hpp>
#include <functional>
#include <memory>
#include <string>

namespace LAEEB::Editor {

/// Displays the 3D scene rendered into a DirectX 11 offscreen render target.
/// Includes Play/Pause/Stop simulation toolbar and wireframe toggle.
class ViewportPanel {
public:
    ViewportPanel(DX11OffscreenViewport* offscreen, DX11SceneRenderer* scene, OrbitCamera* camera);

    void OnRender(ID3D11DeviceContext* ctx, float elapsedTime);
    void OnRenderPyro(float hgAnisotropy, int styleOverride, int activeStylePreset);
    void OnRenderParticles();
    void DrawUI();

    void SetActiveScene(std::shared_ptr<Scene> scene) { m_EcsScene = std::move(scene); }
    void SetPyroRenderer(DX11PyroRenderer* pyro)      { m_Pyro = pyro; }
    void SetParticleRenderer(DX11ParticleRenderer* p) { m_Particles = p; }
    void SetHumanoid(HumanoidCharacter* h, bool visible = true) { m_Humanoid = h; m_ShowHumanoid = visible; }
    void SetGame(PyroArenaGame* game)                 { m_Game = game; }
    void SetSelectedEntity(EntityID id)               { m_SelectedEntity = id; }
    void SetOnEntitySelected(std::function<void(EntityID)> cb) { m_OnEntitySelected = std::move(cb); }

    void SetSimulationState(bool* isPlaying, std::function<void()> onStopCallback = nullptr) {
        m_IsPlaying    = isPlaying;
        m_OnStop       = std::move(onStopCallback);
    }

    void SetGpuName(const std::string& gpuName) { m_GpuName = gpuName; }

    uint32_t GetWidth()  const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }
    bool     IsFocused() const { return m_Focused; }
    bool     IsHovered() const { return m_Hovered; }

private:
    DX11OffscreenViewport*   m_Offscreen    = nullptr;
    DX11SceneRenderer*       m_Scene        = nullptr;
    DX11PyroRenderer*        m_Pyro         = nullptr;
    DX11ParticleRenderer*    m_Particles    = nullptr;
    HumanoidCharacter*       m_Humanoid     = nullptr;
    PyroArenaGame*           m_Game         = nullptr;
    EntityID                 m_SelectedEntity = NullEntity;
    int                      m_GizmoMode      = 0;  // 0=Move (W), 1=Rotate (E), 2=Scale (R)
    int                      m_GizmoDragAxis  = -1; // -1=none, 0=X, 1=Y, 2=Z
    std::function<void(EntityID)> m_OnEntitySelected;
    bool                     m_ShowHumanoid = true;
    OrbitCamera*             m_Camera       = nullptr;
    std::shared_ptr<Scene>   m_EcsScene;

    glm::vec3 m_LastLightDir       { -0.45f, -0.82f, -0.35f };
    float     m_LastLightIntensity = 2.2f;

    bool*                 m_IsPlaying = nullptr;
    std::function<void()> m_OnStop;
    std::string           m_GpuName   = "DirectX 11";

    uint32_t m_Width    = 1280;
    uint32_t m_Height   = 720;
    bool     m_Focused  = false;
    bool     m_Hovered  = false;
};

} // namespace LAEEB::Editor
