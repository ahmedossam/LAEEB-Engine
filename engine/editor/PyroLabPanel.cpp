#include "PyroLabPanel.h"
#include "engine/core/Log.h"
#include <algorithm>
#include <numeric>

namespace LAEEB::Editor {

PyroLabPanel::PyroLabPanel(engine::simulation::PyroSolver* solver, DX11PyroRenderer* gpuPyro)
    : m_Solver(solver), m_GpuPyro(gpuPyro) {
    if (m_Solver) {
        m_SliceZ = m_Solver->resolution().z / 2;
    }
    InjectDefaultBurst();
}

void PyroLabPanel::InjectDefaultBurst() {
    glm::vec3 dir{ m_EmitDir[0], m_EmitDir[1], m_EmitDir[2] };
    float len = glm::length(dir);
    if (len > 1e-4f) dir /= len;
    else dir = { 0.0f, 1.0f, 0.0f };

    if (m_GpuPyro && m_GpuPyro->IsReady()) {
        m_GpuPyro->Inject(
            { m_EmitterPos[0], m_EmitterPos[1], m_EmitterPos[2] },
            m_EmitterRadius, m_EmitterDensity, m_EmitterTemp, m_EmitterFuel,
            dir * m_EmitterVelocityY, 0.35f
        );
    }
    if (m_Solver) {
        engine::simulation::Vec3 pos{ m_EmitterPos[0], m_EmitterPos[1], m_EmitterPos[2] };
        engine::simulation::Vec3 vel{ dir.x * m_EmitterVelocityY, dir.y * m_EmitterVelocityY, dir.z * m_EmitterVelocityY };
        m_Solver->inject(pos, m_EmitterRadius, m_EmitterDensity, m_EmitterTemp, m_EmitterFuel, vel);
    }
}

void PyroLabPanel::OnUpdate(float dt) {
    float clampedDt = std::min(dt, 0.033f);
    if (!m_IsPlaying) return;

    if (!m_UseSceneEmitter && m_ContinuousBurst) {
        InjectDefaultBurst();
    }
    if (m_GpuPyro && m_GpuPyro->IsReady()) {
        m_GpuPyro->Step(clampedDt);
    } else if (m_Solver) {
        m_Solver->step(clampedDt);
    }
    m_SimulationTime += clampedDt;
}

void PyroLabPanel::Draw() {
    ImGui::Begin("Pyro & Volumetric Lab");

    bool usingGpu = (m_GpuPyro && m_GpuPyro->IsReady());
    uint32_t res = usingGpu ? m_GpuPyro->GetResolution()
                            : (m_Solver ? m_Solver->resolution().x : 64);

    // Transport Bar
    if (usingGpu) {
        ImGui::TextColored(ImVec4(0.30f, 0.88f, 0.60f, 1.0f), "GPU HLSL COMPUTE + RAYMARCH (%ux%ux%u)", res, res, res);
    } else {
        ImGui::TextDisabled("CPU REFERENCE SOLVER (%ux%ux%u)", res, res, res);
    }
    ImGui::Spacing();

    if (m_IsPlaying) {
        if (ImGui::Button("Pause", ImVec2(76, 28))) m_IsPlaying = false;
    } else {
        if (ImGui::Button("Play", ImVec2(76, 28)))  m_IsPlaying = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Step", ImVec2(64, 28))) {
        m_IsPlaying = false;
        if (m_ContinuousBurst) InjectDefaultBurst();
        if (usingGpu) m_GpuPyro->Step(0.016f);
        else if (m_Solver) m_Solver->step(0.016f);
        m_SimulationTime += 0.016f;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset", ImVec2(68, 28))) {
        if (usingGpu) m_GpuPyro->Reset();
        if (m_Solver) m_Solver->reset();
        m_SimulationTime = 0.0f;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("| %.1fs", m_SimulationTime);

    ImGui::Separator();

    // Source Emitter & Presets
    if (ImGui::CollapsingHeader("Emitter & Volumetric Presets", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Drive From Scene PyroVolume Entity", &m_UseSceneEmitter);
        if (m_UseSceneEmitter) {
            ImGui::TextDisabled("Select PyroCloudVolume in Hierarchy to aim Flamethrower / Wind / Presets in Inspector.");
        }

        if (ImGui::Button("Inject Burst", ImVec2(110, 26))) {
            InjectDefaultBurst();
        }
        ImGui::SameLine();
        ImGui::Checkbox("Lab Continuous", &m_ContinuousBurst);

        if (ImGui::Button("Wildfire")) {
            m_UseSceneEmitter = false;
            m_EmitterPos[0] = 0.5f; m_EmitterPos[1] = 0.14f; m_EmitterPos[2] = 0.5f;
            m_EmitDir[0] = 0.0f; m_EmitDir[1] = 1.0f; m_EmitDir[2] = 0.0f;
            m_EmitterDensity = 2.2f; m_EmitterTemp = 3.2f; m_EmitterFuel = 1.8f;
            m_EmitterRadius  = 0.11f; m_EmitterVelocityY = 3.0f;
            m_StyleOverride  = 0;
            InjectDefaultBurst();
        }
        ImGui::SameLine();
        if (ImGui::Button("Flamethrower")) {
            m_UseSceneEmitter = false;
            m_EmitterPos[0] = 0.15f; m_EmitterPos[1] = 0.35f; m_EmitterPos[2] = 0.5f;
            m_EmitDir[0] = 1.0f; m_EmitDir[1] = 0.12f; m_EmitDir[2] = 0.0f;
            m_EmitterDensity = 1.6f; m_EmitterTemp = 4.2f; m_EmitterFuel = 2.4f;
            m_EmitterRadius  = 0.08f; m_EmitterVelocityY = 4.5f;
            m_StyleOverride  = 0;
            InjectDefaultBurst();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cumulus")) {
            m_UseSceneEmitter = false;
            m_EmitterPos[0] = 0.5f; m_EmitterPos[1] = 0.18f; m_EmitterPos[2] = 0.5f;
            m_EmitDir[0] = 0.0f; m_EmitDir[1] = 1.0f; m_EmitDir[2] = 0.0f;
            m_EmitterDensity = 1.6f; m_EmitterTemp = 0.35f; m_EmitterFuel = 0.0f;
            m_EmitterRadius  = 0.17f; m_EmitterVelocityY = 1.3f;
            m_StyleOverride  = 0;
            InjectDefaultBurst();
        }
        ImGui::SameLine();
        if (ImGui::Button("Ink Cloud")) {
            m_UseSceneEmitter = false;
            m_EmitterPos[0] = 0.5f; m_EmitterPos[1] = 0.18f; m_EmitterPos[2] = 0.5f;
            m_EmitDir[0] = 0.0f; m_EmitDir[1] = 1.0f; m_EmitDir[2] = 0.0f;
            m_EmitterDensity = 3.2f; m_EmitterTemp = 0.2f; m_EmitterFuel = 0.0f;
            m_EmitterRadius  = 0.13f; m_EmitterVelocityY = 1.2f;
            m_StyleOverride  = 3;
            InjectDefaultBurst();
        }

        if (!m_UseSceneEmitter) {
            ImGui::SliderFloat3("Emitter Pos", m_EmitterPos, 0.10f, 0.90f, "%.2f");
            ImGui::SliderFloat3("Jet Direction", m_EmitDir, -1.0f, 1.0f, "%.2f");
            ImGui::SliderFloat("Jet Speed", &m_EmitterVelocityY, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("Radius", &m_EmitterRadius, 0.04f, 0.30f, "%.2f");
            ImGui::SliderFloat("Density", &m_EmitterDensity, 0.1f, 5.0f, "%.2f");
            ImGui::SliderFloat("Temperature", &m_EmitterTemp, 0.0f, 5.0f, "%.2f");
            ImGui::SliderFloat("Fuel", &m_EmitterFuel, 0.0f, 3.0f, "%.2f");
        }
    }

    // GPU Solver Physics (Stages 2 & 3)
    if (usingGpu && ImGui::CollapsingHeader("GPU Fluid Physics (Stages 2 & 3)", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& sim = m_GpuPyro->GetSimSettings();

        const char* resLabels[] = { "64^3 (Fast)", "96^3 (High)", "128^3 (Ultra)" };
        int resIdx = (res <= 64) ? 0 : (res <= 96 ? 1 : 2);
        if (ImGui::Combo("Grid Resolution", &resIdx, resLabels, 3)) {
            uint32_t newRes = (resIdx == 0) ? 64u : (resIdx == 1 ? 96u : 128u);
            m_GpuPyro->SetResolution(newRes);
            InjectDefaultBurst();
        }

        ImGui::SliderFloat("Buoyancy", &sim.Buoyancy, 0.0f, 8.0f, "%.2f");
        ImGui::SliderFloat("Vorticity Curls", &sim.Vorticity, 0.0f, 10.0f, "%.2f");
        ImGui::SliderFloat("Dissipation", &sim.Dissipation, 0.05f, 2.0f, "%.2f");
        ImGui::SliderFloat("Cooling Rate", &sim.CoolingRate, 0.1f, 3.0f, "%.2f");
        ImGui::SliderInt("Jacobi Iterations", &sim.JacobiIterations, 4, 32);
        ImGui::SliderFloat("HG Scattering (g)", &m_HGAnisotropy, -0.5f, 0.85f, "%.2f");

        const char* styleLabels[] = { "Follow Style Profile", "Realistic", "Cel / Anime", "Pixel Retro", "Ink Wash" };
        int styleIdx = m_StyleOverride + 1;
        if (ImGui::Combo("Volume Style", &styleIdx, styleLabels, 5)) {
            m_StyleOverride = styleIdx - 1;
        }
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
