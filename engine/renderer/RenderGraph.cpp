#include "RenderGraph.h"
#include "engine/core/Log.h"
#include <chrono>
#include <algorithm>

namespace LAEEB {

RenderGraph::RenderGraph() {
    SetupDefaultPipeline();
}

void RenderGraph::AddPass(RenderGraphPass pass) {
    m_Passes.push_back(std::move(pass));
}

void RenderGraph::ClearPasses() {
    m_Passes.clear();
}

RenderGraphPass* RenderGraph::FindPass(const std::string& name) {
    for (auto& pass : m_Passes) {
        if (pass.Name == name)
            return &pass;
    }
    return nullptr;
}

void RenderGraph::SetPassEnabled(const std::string& name, bool enabled) {
    auto* p = FindPass(name);
    if (p) p->Enabled = enabled;
}

float RenderGraph::GetTotalGpuTimeMs() const {
    float total = 0.0f;
    for (const auto& pass : m_Passes) {
        if (pass.Enabled)
            total += pass.ExecutionTimeMs;
    }
    return total;
}

void RenderGraph::Execute() {
    for (auto& pass : m_Passes) {
        if (!pass.Enabled || !pass.ExecuteFn) {
            pass.ExecutionTimeMs = 0.0f;
            continue;
        }

        auto start = std::chrono::high_resolution_clock::now();
        pass.ExecuteFn();
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float, std::milli> duration = end - start;

        pass.ExecutionTimeMs = duration.count();
    }
}

void RenderGraph::SetupDefaultPipeline() {
    m_Passes.clear();

    // 1. Shadow Prepass
    {
        RenderGraphPass p;
        p.Name = "Shadow Depth Pass";
        p.Type = PassType::Raster;
        p.Description = "Renders directional light cascaded depth map for sun light shadow casting.";
        p.ShaderName = "shadow_depth.vert.spv";
        p.Inputs = {};
        p.Outputs = { "ShadowMap (2048x2048 D32F)" };
        p.Enabled = true;
        p.ExecutionTimeMs = 0.28f;
        m_Passes.push_back(p);
    }

    // 2. Opaque Geometry Pass
    {
        RenderGraphPass p;
        p.Name = "Opaque Geometry Pass";
        p.Type = PassType::Raster;
        p.Description = "Draws scene geometry (cube, sphere, grid) with half-Lambert diffuse shading and shadow testing.";
        p.ShaderName = "scene_unlit.vert.spv, scene_unlit.frag.spv";
        p.Inputs = { "ShadowMap" };
        p.Outputs = { "SceneColor (HDR RGBA16F)", "SceneDepth (D32F)" };
        p.Enabled = true;
        p.ExecutionTimeMs = 1.15f;
        m_Passes.push_back(p);
    }

    // 3. Volumetric Pyro Pass
    {
        RenderGraphPass p;
        p.Name = "Volumetric Pyro Pass";
        p.Type = PassType::Compute;
        p.Description = "Eulerian grid fluid simulation and volume raymarching through smoke density and temperature fields.";
        p.ShaderName = "pyro_raymarch.comp.spv";
        p.Inputs = { "SceneColor", "SceneDepth", "FluidDensityGrid (128^3)" };
        p.Outputs = { "SceneColor (Accumulated)" };
        p.Enabled = true;
        p.ExecutionTimeMs = 2.42f;
        m_Passes.push_back(p);
    }

    // 4. Post-Process & ToneMap
    {
        RenderGraphPass p;
        p.Name = "Post-Process & ToneMap";
        p.Type = PassType::Compute;
        p.Description = "ACES color space transformation, filmic tone mapping curve, and gamma 2.2 color correction.";
        p.ShaderName = "tonemap.comp.spv";
        p.Inputs = { "SceneColor" };
        p.Outputs = { "LDR Color (RGBA8)" };
        p.Enabled = true;
        p.ExecutionTimeMs = 0.35f;
        m_Passes.push_back(p);
    }

    // 5. ImGui Editor UI
    {
        RenderGraphPass p;
        p.Name = "ImGui Editor UI Overlay";
        p.Type = PassType::Raster;
        p.Description = "Draws dockable editor panels, scene hierarchy, inspector, console, and interactive graph views.";
        p.ShaderName = "imgui.vert, imgui.frag";
        p.Inputs = { "LDR Color", "FontAtlas" };
        p.Outputs = { "Swapchain Image (Presentation)" };
        p.Enabled = true;
        p.ExecutionTimeMs = 0.85f;
        m_Passes.push_back(p);
    }
}

} // namespace LAEEB
