#pragma once

#include "engine/simulation/PyroSolver.hpp"
#include "engine/renderer/backend/dx11/DX11PyroRenderer.h"
#include <imgui.h>
#include <memory>
#include <string>

namespace LAEEB::Editor {

class PyroLabPanel {
public:
    explicit PyroLabPanel(engine::simulation::PyroSolver* solver, DX11PyroRenderer* gpuPyro = nullptr);

    void SetGpuPyro(DX11PyroRenderer* gpuPyro) { m_GpuPyro = gpuPyro; }

    void OnUpdate(float dt);
    void Draw();

    bool IsPlaying() const { return m_IsPlaying; }
    void SetPlaying(bool play) { m_IsPlaying = play; }
    bool IsUsingSceneEmitter() const { return m_UseSceneEmitter; }

    float GetHGAnisotropy() const { return m_HGAnisotropy; }
    int   GetVolumeStyleOverride() const { return m_StyleOverride; }

private:
    void InjectDefaultBurst();

    engine::simulation::PyroSolver* m_Solver  = nullptr;
    DX11PyroRenderer*               m_GpuPyro = nullptr;

    bool  m_IsPlaying       = true;
    bool  m_ContinuousBurst = true;
    float m_SimulationTime  = 0.0f;

    // Emitter settings
    float m_EmitterPos[3]    = { 0.5f, 0.14f, 0.5f }; // Normalized 0-1
    float m_EmitDir[3]       = { 0.0f, 1.0f, 0.0f };  // 3D jet direction
    float m_EmitterRadius    = 0.12f;
    float m_EmitterDensity   = 2.2f;
    float m_EmitterTemp      = 2.8f;
    float m_EmitterFuel      = 1.4f;
    float m_EmitterVelocityY = 2.8f;
    bool  m_UseSceneEmitter  = true;

    // Stage 3 raymarch controls
    float m_HGAnisotropy     = 0.45f;
    int   m_StyleOverride    = -1; // -1 = follow active Style Profile

    // CPU slice visualizer settings
    int   m_SliceZ    = 32;
    int   m_FieldType = 0; // 0 = Density, 1 = Temperature, 2 = Fuel
};

} // namespace LAEEB::Editor
