#include "RenderGraphPanel.h"
#include <imgui.h>
#include <cstdio>

namespace LAEEB::Editor {

RenderGraphPanel::RenderGraphPanel(RenderGraph* graph)
    : m_Graph(graph) {}

void RenderGraphPanel::Draw() {
    ImGui::Begin("Render Graph");

    if (!m_Graph) {
        ImGui::TextDisabled("No Render Graph available.");
        ImGui::End();
        return;
    }

    auto& passes = m_Graph->GetPasses();
    float totalTime = m_Graph->GetTotalGpuTimeMs();

    // Summary Header
    ImGui::Text("Pipeline Passes: %d", static_cast<int>(passes.size()));
    ImGui::SameLine();
    ImGui::Text("| CPU command recording: ");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "%.2f ms", totalTime);
    ImGui::SameLine();
    ImGui::Text("(GPU timing unavailable)");

    ImGui::Separator();

    // Visual Timing Breakdown Bar
    ImGui::Text("Pass Execution Breakdown:");
    ImVec2 barPos = ImGui::GetCursorScreenPos();
    float barWidth = ImGui::GetContentRegionAvail().x;
    float barHeight = 22.0f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    ImU32 passColors[] = {
        IM_COL32(70, 130, 180, 255),  // Steel Blue (Shadow)
        IM_COL32(60, 179, 113, 255),  // Medium Sea Green (Geometry)
        IM_COL32(238, 118, 0, 255),   // Warm Amber / Orange (Pyro)
        IM_COL32(147, 112, 219, 255), // Purple (ToneMap)
        IM_COL32(100, 149, 237, 255), // Cornflower (UI)
        IM_COL32(128, 128, 128, 255)
    };

    float currentX = barPos.x;
    float safeTotal = (totalTime > 0.001f) ? totalTime : 1.0f;

    for (size_t i = 0; i < passes.size(); ++i) {
        const auto& pass = passes[i];
        if (!pass.Enabled) continue;

        float segmentWidth = (pass.ExecutionTimeMs / safeTotal) * barWidth;
        if (segmentWidth < 4.0f) segmentWidth = 4.0f;

        ImU32 col = passColors[i % (sizeof(passColors) / sizeof(passColors[0]))];
        drawList->AddRectFilled(
            ImVec2(currentX, barPos.y),
            ImVec2(currentX + segmentWidth, barPos.y + barHeight),
            col,
            3.0f
        );

        // Tooltip when hovering over bar segment
        if (ImGui::IsMouseHoveringRect(ImVec2(currentX, barPos.y), ImVec2(currentX + segmentWidth, barPos.y + barHeight))) {
            ImGui::BeginTooltip();
            ImGui::Text("%s: %.2f ms (%.1f%%)", pass.Name.c_str(), pass.ExecutionTimeMs, (pass.ExecutionTimeMs / safeTotal) * 100.0f);
            ImGui::EndTooltip();
        }

        currentX += segmentWidth;
    }
    ImGui::Dummy(ImVec2(barWidth, barHeight + 6.0f));

    ImGui::Separator();

    // Two column layout: Left = Pass List / Stage Flow, Right = Pass Inspector
    ImGui::Columns(2, "RenderGraphColumns", true);
    ImGui::SetColumnWidth(0, 360.0f);

    ImGui::TextDisabled("PIPELINE STAGE FLOW");
    ImGui::Spacing();

    for (int i = 0; i < static_cast<int>(passes.size()); ++i) {
        auto& pass = passes[i];

        ImGui::PushID(i);

        bool isSelected = (m_SelectedPassIndex == i);

        // Card header style
        ImGuiSelectableFlags flags = ImGuiSelectableFlags_SpanAllColumns;
        char label[128];
        snprintf(label, sizeof(label), "%d. %s", i + 1, pass.Name.c_str());

        if (ImGui::Selectable(label, isSelected, flags, ImVec2(0, 24.0f))) {
            m_SelectedPassIndex = i;
        }

        // Badges
        ImGui::SameLine(220.0f);
        if (pass.Type == PassType::Raster) {
            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[Raster]");
        } else if (pass.Type == PassType::Compute) {
            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "[Compute]");
        } else {
            ImGui::TextColored(ImVec4(0.8f, 0.4f, 0.9f, 1.0f), "[Transfer]");
        }

        ImGui::SameLine(290.0f);
        if (pass.Enabled) {
            ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.4f, 1.0f), "%.2fms", pass.ExecutionTimeMs);
        } else {
            ImGui::TextDisabled("OFF");
        }

        ImGui::PopID();
    }

    ImGui::NextColumn();

    // Right Column: Pass Details Inspector
    ImGui::TextDisabled("PASS INSPECTOR");
    ImGui::Spacing();

    if (m_SelectedPassIndex >= 0 && m_SelectedPassIndex < static_cast<int>(passes.size())) {
        auto& selected = passes[m_SelectedPassIndex];

        ImGui::TextColored(ImVec4(0.95f, 0.95f, 0.95f, 1.0f), "%s", selected.Name.c_str());
        ImGui::Spacing();

        ImGui::Checkbox("Enable Pass", &selected.Enabled);
        ImGui::Spacing();

        ImGui::Text("Execution Time:  %.2f ms (%.1f%% of frame)",
            selected.ExecutionTimeMs,
            (safeTotal > 0.0f) ? (selected.ExecutionTimeMs / safeTotal) * 100.0f : 0.0f
        );

        const char* typeStr = (selected.Type == PassType::Raster) ? "Raster Graphics" :
                              (selected.Type == PassType::Compute) ? "Compute Shader" : "Transfer";
        ImGui::Text("Pass Type:       %s", typeStr);
        ImGui::Text("Bound Shaders:   %s", selected.ShaderName.c_str());

        ImGui::Separator();
        ImGui::Text("Description:");
        ImGui::TextWrapped("%s", selected.Description.c_str());

        ImGui::Separator();
        ImGui::Text("Inputs:");
        if (selected.Inputs.empty()) {
            ImGui::BulletText("None (Source stage)");
        } else {
            for (const auto& in : selected.Inputs) {
                ImGui::BulletText("%s", in.c_str());
            }
        }

        ImGui::Spacing();
        ImGui::Text("Outputs:");
        if (selected.Outputs.empty()) {
            ImGui::BulletText("None (Sink stage)");
        } else {
            for (const auto& out : selected.Outputs) {
                ImGui::BulletText("%s", out.c_str());
            }
        }
    } else {
        ImGui::TextDisabled("Select a pass on the left to inspect its pipeline details.");
    }

    ImGui::Columns(1);
    ImGui::End();
}

} // namespace LAEEB::Editor
