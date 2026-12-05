#include "LearningPanel.h"
#include <imgui.h>

namespace LAEEB::Editor {

LearningPanel::LearningPanel(LearningModule* module)
    : m_Module(module) {}

void LearningPanel::Draw() {
    ImGui::Begin("Learning Mode");

    if (!m_Module) {
        ImGui::TextDisabled("No Learning Module loaded.");
        ImGui::End();
        return;
    }

    const auto& lessons = m_Module->GetLessons();
    size_t activeIdx = m_Module->GetActiveLessonIndex();

    // Two column layout: Left = Curriculum Sidebar, Right = 4-Layer Lesson Viewer
    ImGui::Columns(2, "LearningColumns", true);
    ImGui::SetColumnWidth(0, 260.0f);

    ImGui::TextDisabled("GUIDED LESSONS");
    ImGui::Spacing();

    for (size_t i = 0; i < lessons.size(); ++i) {
        bool selected = (i == activeIdx);
        char label[128];
        snprintf(label, sizeof(label), "%zu. %s", i + 1, lessons[i].Title.c_str());

        if (ImGui::Selectable(label, selected, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0, 26.0f))) {
            m_Module->SetActiveLessonIndex(i);
        }
        ImGui::TextDisabled("   [%s]", lessons[i].Category.c_str());
        ImGui::Spacing();
    }

    ImGui::NextColumn();

    // Active Lesson Content
    if (activeIdx < lessons.size()) {
        const auto& lesson = lessons[activeIdx];

        ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "%s", lesson.Title.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("| %s", lesson.Category.c_str());

        ImGui::Spacing();
        ImGui::TextWrapped("%s", lesson.Summary.c_str());
        ImGui::Spacing();

        if (ImGui::Button("Apply Lesson Scenario to Scene (+)", ImVec2(240, 28))) {
            if (m_OnApplyLesson) {
                m_OnApplyLesson(activeIdx);
            }
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(Configures viewport & solver to illustrate this concept)");

        ImGui::Separator();

        // The 4 Synchronized Explanation Layers
        if (ImGui::BeginTabBar("LessonLayersTabs")) {

            // LAYER 1: Physical Intuition
            if (ImGui::BeginTabItem("1. Physical Intuition")) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.95f, 0.85f, 0.4f, 1.0f), "Phenomenological Understanding:");
                ImGui::Spacing();
                ImGui::TextWrapped("%s", lesson.PhysicalIntuition.c_str());
                ImGui::EndTabItem();
            }

            // LAYER 2: Mathematical Formulation
            if (ImGui::BeginTabItem("2. Mathematical Formulation")) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.4f, 0.95f, 0.5f, 1.0f), "Governing Equations & Physics Formulations:");
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.10f, 0.14f, 1.0f));
                ImGui::BeginChild("MathBox", ImVec2(0, 160), true);
                ImGui::TextUnformatted(lesson.MathFormulation.c_str());
                ImGui::EndChild();
                ImGui::PopStyleColor();

                ImGui::EndTabItem();
            }

            // LAYER 3: Shader & C++ Implementation
            if (ImGui::BeginTabItem("3. Shader & C++ Code")) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.4f, 0.75f, 1.0f, 1.0f), "Engine Implementation Lines:");
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.06f, 0.08f, 0.11f, 1.0f));
                ImGui::BeginChild("CodeBox", ImVec2(0, 160), true);
                ImGui::TextUnformatted(lesson.CodeImplementation.c_str());
                ImGui::EndChild();
                ImGui::PopStyleColor();

                ImGui::EndTabItem();
            }

            // LAYER 4: GPU Memory & Performance Impact
            if (ImGui::BeginTabItem("4. GPU Memory & Performance")) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "Hardware, Bandwidth & Workgroup Analysis:");
                ImGui::Spacing();
                ImGui::TextWrapped("%s", lesson.GpuPerfImpact.c_str());
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }

    ImGui::Columns(1);
    ImGui::End();
}

} // namespace LAEEB::Editor
