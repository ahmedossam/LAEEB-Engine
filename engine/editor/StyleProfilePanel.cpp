#include "StyleProfilePanel.h"
#include "engine/core/Log.h"
#include <gtc/type_ptr.hpp>

namespace LAEEB::Editor {

StyleProfilePanel::StyleProfilePanel(StyleProfileManager* manager)
    : m_Manager(manager) {}

void StyleProfilePanel::Draw() {
    ImGui::Begin("Style Profiles");

    if (!m_Manager) {
        ImGui::TextDisabled("No Style Profile Manager available.");
        ImGui::End();
        return;
    }

    auto& active = m_Manager->GetActiveProfile();
    bool changed = false;

    // Preset Selection Toolbar
    ImGui::TextDisabled("VISUAL PRESETS");
    ImGui::Spacing();

    auto PresetButton = [&](const char* name, StylePreset preset, ImVec4 accent) {
        bool isCurrent = (active.Preset == preset);
        if (isCurrent) {
            ImGui::PushStyleColor(ImGuiCol_Button, accent);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(accent.x * 1.1f, accent.y * 1.1f, accent.z * 1.1f, 1.0f));
        }
        if (ImGui::Button(name, ImVec2(105, 32))) {
            m_Manager->ApplyPreset(preset);
            changed = true;
        }
        if (isCurrent) {
            ImGui::PopStyleColor(2);
        }
    };

    PresetButton("Realistic", StylePreset::Realistic, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
    ImGui::SameLine();
    PresetButton("Cel / Anime", StylePreset::Cel, ImVec4(0.9f, 0.4f, 0.2f, 1.0f));
    ImGui::SameLine();
    PresetButton("Pixel Retro", StylePreset::Pixel, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
    ImGui::SameLine();
    PresetButton("Ink Wash", StylePreset::Ink, ImVec4(0.4f, 0.3f, 0.6f, 1.0f));
    ImGui::SameLine();
    PresetButton("Custom", StylePreset::Custom, ImVec4(0.7f, 0.6f, 0.2f, 1.0f));

    ImGui::Separator();

    // Active Profile Name & Split Compare
    ImGui::Text("Active Profile: ");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "%s", active.Name.c_str());

    ImGui::Spacing();
    bool splitEnabled = m_Manager->IsSplitCompareEnabled();
    if (ImGui::Checkbox("Side-by-Side Split View Comparison", &splitEnabled)) {
        m_Manager->SetSplitCompareEnabled(splitEnabled);
    }
    if (splitEnabled) {
        float splitPos = m_Manager->GetSplitPosition();
        if (ImGui::SliderFloat("Split Position", &splitPos, 0.05f, 0.95f, "Original | %.0f%% | Styled")) {
            m_Manager->SetSplitPosition(splitPos);
        }
    }

    ImGui::Separator();

    // Shading & Stylization Ramps
    if (ImGui::CollapsingHeader("Shading & Light Ramps", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::SliderInt("Banding Steps (Quantization)", &active.BandingSteps, 1, 12)) {
            changed = true;
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(1 = smooth, 2-4 = cel)");

        if (ImGui::SliderFloat("Density Scale", &active.DensityScale, 0.1f, 5.0f, "%.2f")) {
            changed = true;
        }
        if (ImGui::SliderFloat("Key Light Intensity", &active.LightIntensity, 0.0f, 6.0f, "%.2f")) {
            changed = true;
        }
        if (ImGui::SliderFloat("Surface Roughness", &active.Roughness, 0.0f, 1.0f, "%.2f")) {
            changed = true;
        }
    }

    // Outlines & Contours
    if (ImGui::CollapsingHeader("Outlines & Edges", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::SliderFloat("Outline Width", &active.OutlineWidth, 0.0f, 5.0f, "%.1f px")) {
            changed = true;
        }
        if (active.OutlineWidth > 0.01f) {
            if (ImGui::ColorEdit4("Outline Color", glm::value_ptr(active.OutlineColor))) {
                changed = true;
            }
        }
        if (ImGui::SliderFloat("Dither Strength", &active.DitherStrength, 0.0f, 1.0f, "%.2f")) {
            changed = true;
        }
    }

    // Color Grading & Tonemapping
    if (ImGui::CollapsingHeader("Palette & Tone Mapping", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::ColorEdit4("Color Palette Tint", glm::value_ptr(active.Tint))) {
            changed = true;
        }
        if (ImGui::SliderFloat("Saturation", &active.Saturation, 0.0f, 2.5f, "%.2f")) {
            changed = true;
        }
        if (ImGui::SliderFloat("Contrast", &active.Contrast, 0.5f, 2.5f, "%.2f")) {
            changed = true;
        }
        if (ImGui::SliderFloat("Exposure", &active.Exposure, 0.2f, 3.0f, "%.2f")) {
            changed = true;
        }
    }

    ImGui::Separator();

    // Profile Management (Save / Duplicate)
    ImGui::PushItemWidth(180);
    ImGui::InputText("##NewProfileName", m_NewProfileName, sizeof(m_NewProfileName));
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if (ImGui::Button("Duplicate as Custom")) {
        StyleProfile custom = active;
        custom.Name = m_NewProfileName;
        custom.Preset = StylePreset::Custom;
        m_Manager->AddCustomProfile(custom);
        changed = true;
    }

    ImGui::SameLine();
    if (ImGui::Button("Save to JSON")) {
        active.SaveToFile("assets/styles/" + active.Name + ".json");
    }

    if (changed && m_OnStyleChanged) {
        m_OnStyleChanged(active);
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
