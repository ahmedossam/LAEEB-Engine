#include "PerformancePanel.h"
#include "engine/core/LAEEBTime.h"
#include "engine/scene/OrbitCamera.h"
#include <numeric>
#include <algorithm>

namespace LAEEB::Editor {

PerformancePanel::PerformancePanel() {
    m_FrameTimeHistory.resize(m_MaxHistorySamples, 16.6f);
}

void PerformancePanel::Draw(const OrbitCamera* camera, uint32_t viewportWidth, uint32_t viewportHeight) {
    ImGui::Begin("Performance");

    float dt = Time::GetDeltaTime();
    float dtMs = dt * 1000.0f;
    float fps = 1.0f / (dt + 1e-6f);

    // Record sample
    m_FrameTimeHistory.erase(m_FrameTimeHistory.begin());
    m_FrameTimeHistory.push_back(dtMs);

    float minMs = *std::min_element(m_FrameTimeHistory.begin(), m_FrameTimeHistory.end());
    float maxMs = *std::max_element(m_FrameTimeHistory.begin(), m_FrameTimeHistory.end());
    float avgMs = std::accumulate(m_FrameTimeHistory.begin(), m_FrameTimeHistory.end(), 0.0f) / m_FrameTimeHistory.size();

    ImGui::Text("FPS:          ");
    ImGui::SameLine();
    ImVec4 fpsColor = (fps >= 55.0f) ? ImVec4(0.2f, 0.9f, 0.3f, 1.0f) :
                      (fps >= 30.0f) ? ImVec4(1.0f, 0.8f, 0.2f, 1.0f) :
                                       ImVec4(0.9f, 0.2f, 0.2f, 1.0f);
    ImGui::TextColored(fpsColor, "%.1f", fps);

    ImGui::Text("Frame Time:   %.2f ms (Avg: %.2f ms)", dtMs, avgMs);
    ImGui::Text("Min/Max:      %.2f ms / %.2f ms", minMs, maxMs);
    ImGui::Text("Total Frames: %llu", static_cast<unsigned long long>(Time::GetFrameCount()));

    ImGui::Separator();

    // Plot histogram/line
    char overlay[64];
    snprintf(overlay, sizeof(overlay), "%.2f ms", dtMs);
    ImGui::PlotLines("##FramePlot", m_FrameTimeHistory.data(), static_cast<int>(m_FrameTimeHistory.size()),
                     0, overlay, 0.0f, std::max(33.3f, maxMs * 1.2f), ImVec2(0, 70));

    ImGui::Separator();
    ImGui::Text("Viewport Resolution: %u x %u", viewportWidth, viewportHeight);

    if (camera) {
        glm::vec3 pos = camera->GetPosition();
        ImGui::Text("Camera Pos:    (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
        ImGui::Text("Camera Dist:   %.2f", camera->GetDistance());
        ImGui::Text("Yaw / Pitch:   %.1f deg / %.1f deg", camera->GetYaw(), camera->GetPitch());
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
