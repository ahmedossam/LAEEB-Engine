#pragma once

#include <imgui.h>
#include <cmath>

namespace LAEEB::Editor::Icons {

    /// Draws a crisp green Play triangle button (returns true if clicked)
    inline bool PlayButton(const char* id, float size = 24.0f, bool active = false) {
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::PushStyleColor(ImGuiCol_Button,        active ? ImVec4(0.18f, 0.58f, 0.30f, 1.0f) : ImVec4(0.14f, 0.34f, 0.20f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.66f, 0.36f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.16f, 0.50f, 0.26f, 1.0f));
        bool clicked = ImGui::Button(id, ImVec2(size + 6.0f, size));
        ImGui::PopStyleColor(3);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 c(pos.x + (size + 6.0f) * 0.5f, pos.y + size * 0.5f);
        float r = size * 0.27f;
        dl->AddTriangleFilled(
            ImVec2(c.x - r * 0.7f, c.y - r),
            ImVec2(c.x - r * 0.7f, c.y + r),
            ImVec2(c.x + r * 1.1f, c.y),
            IM_COL32(235, 255, 240, 255)
        );
        return clicked;
    }

    /// Draws a crisp amber Pause bars button
    inline bool PauseButton(const char* id, float size = 24.0f) {
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.62f, 0.44f, 0.12f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.76f, 0.54f, 0.16f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.54f, 0.38f, 0.10f, 1.0f));
        bool clicked = ImGui::Button(id, ImVec2(size + 6.0f, size));
        ImGui::PopStyleColor(3);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 c(pos.x + (size + 6.0f) * 0.5f, pos.y + size * 0.5f);
        float h = size * 0.28f;
        float w = size * 0.11f;
        dl->AddRectFilled(ImVec2(c.x - w * 1.8f, c.y - h), ImVec2(c.x - w * 0.4f, c.y + h), IM_COL32(255, 248, 230, 255), 1.0f);
        dl->AddRectFilled(ImVec2(c.x + w * 0.4f, c.y - h), ImVec2(c.x + w * 1.8f, c.y + h), IM_COL32(255, 248, 230, 255), 1.0f);
        return clicked;
    }

    /// Draws a crisp red Stop square button
    inline bool StopButton(const char* id, float size = 24.0f) {
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.45f, 0.16f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.62f, 0.22f, 0.24f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.38f, 0.13f, 0.15f, 1.0f));
        bool clicked = ImGui::Button(id, ImVec2(size + 6.0f, size));
        ImGui::PopStyleColor(3);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 c(pos.x + (size + 6.0f) * 0.5f, pos.y + size * 0.5f);
        float r = size * 0.24f;
        dl->AddRectFilled(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), IM_COL32(255, 235, 235, 255), 2.0f);
        return clicked;
    }

    /// Draws a compact vector entity icon inline (for Hierarchy list)
    enum class EntityIconType { Default, Camera, Light, Mesh, Pyro, Physics, Neural, AI, Game };

    inline void DrawEntityIcon(EntityIconType type, float size = 14.0f) {
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 c(p.x + size * 0.5f, p.y + size * 0.55f);
        float r = size * 0.36f;

        switch (type) {
            case EntityIconType::Camera:
                dl->AddRectFilled(ImVec2(c.x - r, c.y - r * 0.7f), ImVec2(c.x + r * 0.4f, c.y + r * 0.7f), IM_COL32(100, 195, 245, 255), 2.0f);
                dl->AddTriangleFilled(ImVec2(c.x + r * 0.4f, c.y), ImVec2(c.x + r * 1.1f, c.y - r * 0.6f), ImVec2(c.x + r * 1.1f, c.y + r * 0.6f), IM_COL32(100, 195, 245, 255));
                break;
            case EntityIconType::Light:
                dl->AddCircleFilled(c, r * 0.65f, IM_COL32(255, 215, 85, 255));
                dl->AddCircle(c, r * 1.05f, IM_COL32(255, 215, 85, 160), 8, 1.2f);
                break;
            case EntityIconType::Pyro:
                dl->AddTriangleFilled(ImVec2(c.x, c.y - r * 1.15f), ImVec2(c.x - r * 0.85f, c.y + r * 0.9f), ImVec2(c.x + r * 0.85f, c.y + r * 0.9f), IM_COL32(255, 120, 35, 255));
                dl->AddCircleFilled(ImVec2(c.x, c.y + r * 0.35f), r * 0.45f, IM_COL32(255, 225, 95, 255));
                break;
            case EntityIconType::Physics:
                dl->AddRectFilled(ImVec2(c.x - r * 0.8f, c.y - r * 0.8f), ImVec2(c.x + r * 0.8f, c.y + r * 0.8f), IM_COL32(75, 190, 250, 235), 2.0f);
                dl->AddLine(ImVec2(c.x, c.y - r * 0.4f), ImVec2(c.x, c.y + r * 0.55f), IM_COL32(15, 25, 40, 255), 1.6f);
                break;
            case EntityIconType::Neural:
                dl->AddCircleFilled(ImVec2(c.x - r * 0.6f, c.y - r * 0.4f), r * 0.32f, IM_COL32(60, 220, 245, 255));
                dl->AddCircleFilled(ImVec2(c.x + r * 0.6f, c.y - r * 0.4f), r * 0.32f, IM_COL32(60, 220, 245, 255));
                dl->AddCircleFilled(ImVec2(c.x, c.y + r * 0.6f), r * 0.35f, IM_COL32(255, 180, 60, 255));
                dl->AddLine(ImVec2(c.x - r * 0.6f, c.y - r * 0.4f), ImVec2(c.x, c.y + r * 0.6f), IM_COL32(120, 230, 255, 200), 1.2f);
                dl->AddLine(ImVec2(c.x + r * 0.6f, c.y - r * 0.4f), ImVec2(c.x, c.y + r * 0.6f), IM_COL32(120, 230, 255, 200), 1.2f);
                break;
            case EntityIconType::AI:
                dl->AddCircle(c, r * 0.95f, IM_COL32(195, 125, 255, 255), 6, 1.5f);
                dl->AddCircleFilled(c, r * 0.38f, IM_COL32(110, 235, 255, 255));
                break;
            case EntityIconType::Mesh:
                dl->AddQuad(ImVec2(c.x, c.y - r), ImVec2(c.x + r, c.y - r * 0.3f), ImVec2(c.x, c.y + r * 0.4f), ImVec2(c.x - r, c.y - r * 0.3f), IM_COL32(120, 215, 165, 255), 1.4f);
                dl->AddLine(ImVec2(c.x - r, c.y - r * 0.3f), ImVec2(c.x - r, c.y + r * 0.7f), IM_COL32(120, 215, 165, 220), 1.4f);
                dl->AddLine(ImVec2(c.x + r, c.y - r * 0.3f), ImVec2(c.x + r, c.y + r * 0.7f), IM_COL32(120, 215, 165, 220), 1.4f);
                dl->AddLine(ImVec2(c.x, c.y + r * 0.4f),     ImVec2(c.x, c.y + r * 1.1f),     IM_COL32(120, 215, 165, 220), 1.4f);
                break;
            case EntityIconType::Game:
                dl->AddCircleFilled(c, r * 0.85f, IM_COL32(185, 125, 255, 255));
                break;
            default:
                dl->AddCircle(c, r * 0.65f, IM_COL32(160, 170, 185, 200), 8, 1.3f);
                break;
        }
        ImGui::Dummy(ImVec2(size + 2.0f, size));
    }

} // namespace LAEEB::Editor::Icons
