#pragma once

#include "engine/scene/Scene.h"
#include "engine/scene/OrbitCamera.h"
#include "engine/simulation/HumanoidCharacter.h"
#include "engine/renderer/backend/dx11/DX11PyroRenderer.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace LAEEB::Editor {

struct AgentMessage {
    std::string AgentName;
    std::string ModelTag;
    std::string Content;
    float       TimestampSec = 0.0f;
};

struct RenderTileState {
    int         WorkerID   = -1;
    float       Complexity = 0.5f; // 0..1 importance map weight
    int         Samples    = 64;
    float       Progress   = 0.0f; // 0..1
    bool        Done       = false;
};

/// MAgArRO Multi-AI Scene Rendering Panel:
/// Exports the live LAEEB scene to JSON, streams the Master/Analyst/KB/Worker
/// Blackboard discussion aloud, and visualizes complexity-balanced tile rendering.
class MAgArROPanel {
public:
    MAgArROPanel(std::shared_ptr<Scene> scene, OrbitCamera* camera);

    void SetScene(std::shared_ptr<Scene> scene) { m_Scene = std::move(scene); }
    void SetHumanoid(const HumanoidCharacter* h) { m_Humanoid = h; }
    void SetPyroRenderer(DX11PyroRenderer* pyro) { m_Pyro = pyro; }

    void OnUpdate(float dt);
    void Draw();

    bool ExportSceneJSON(const std::string& outPath) const;

private:
    void StartPipeline();

    std::shared_ptr<Scene>   m_Scene;
    OrbitCamera*             m_Camera   = nullptr;
    const HumanoidCharacter* m_Humanoid = nullptr;
    DX11PyroRenderer*        m_Pyro     = nullptr;

    bool  m_HybridRealtimeAuto = false;
    float m_TargetFPS          = 60.0f;
    float m_RealtimeTimer      = 0.0f;

    bool  m_Running      = false;
    bool  m_Completed    = false;
    float m_PipelineTime = 0.0f;
    int   m_CurrentStage = 0;

    std::vector<AgentMessage>        m_Transcript;
    std::array<RenderTileState, 16>  m_Tiles; // 4x4 complexity-balanced tile grid
    std::string                      m_LastExportPath;
    int                              m_TargetSamples = 128;
};

} // namespace LAEEB::Editor
