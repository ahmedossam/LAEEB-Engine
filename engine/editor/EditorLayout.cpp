#include "EditorLayout.h"
#include <imgui_internal.h>

namespace LAEEB::Editor {

EditorLayout::EditorLayout(ProjectConfig& config)
    : m_Config(config) {}

void EditorLayout::BeginDockSpace() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGuiWindowFlags dockFlags =
        ImGuiWindowFlags_NoTitleBar            |
        ImGuiWindowFlags_NoCollapse           |
        ImGuiWindowFlags_NoResize             |
        ImGuiWindowFlags_NoMove               |
        ImGuiWindowFlags_NoBringToFrontOnFocus|
        ImGuiWindowFlags_NoNavFocus           |
        ImGuiWindowFlags_NoDocking            |
        ImGuiWindowFlags_NoBackground         |
        ImGuiWindowFlags_MenuBar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("LAEEB_MainDockSpaceHost", nullptr, dockFlags);
    ImGui::PopStyleVar(3);

    ImGuiID dockspaceId = ImGui::GetID("LAEEB_EditorDockSpace_v2");
    if (!ImGui::DockBuilderGetNode(dockspaceId)) {
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);
        ImGuiID center = dockspaceId;
        ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.16f, nullptr, &center);
        ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.24f, nullptr, &center);
        ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.26f, nullptr, &center);
        ImGui::DockBuilderDockWindow("Viewport", center);
        ImGui::DockBuilderDockWindow("Hierarchy", left);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("Neural Motion Lab", right);
        ImGui::DockBuilderDockWindow("Style Profiles", right);
        ImGui::DockBuilderDockWindow("Pyro & Volumetric Lab", right);
        ImGui::DockBuilderDockWindow("Console", bottom);
        ImGui::DockBuilderDockWindow("MAgArRO AI Renderer", bottom);
        ImGui::DockBuilderDockWindow("Shader Workbench", bottom);
        ImGui::DockBuilderDockWindow("Render Graph", bottom);
        ImGui::DockBuilderDockWindow("Performance", bottom);
        ImGui::DockBuilderDockWindow("Learning Mode", bottom);
        ImGui::DockBuilderDockWindow("AI Technical-Art Assistant", bottom);
        ImGui::DockBuilderFinish(dockspaceId);
    }
    ImGui::DockSpace(dockspaceId, ImVec2(0, 0), ImGuiDockNodeFlags_PassthruCentralNode);
}

void EditorLayout::DrawMenuBar(
    const std::function<void()>& onNewScene,
    const std::function<void()>& onOpenScene,
    const std::function<void()>& onSaveScene,
    const std::function<void()>& onSaveSceneAs,
    const std::function<void()>& onExit
) {
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New Scene", "Ctrl+N")) {
                if (onNewScene) onNewScene();
            }
            if (ImGui::MenuItem("Open Scene...", "Ctrl+O")) {
                if (onOpenScene) onOpenScene();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save Scene", "Ctrl+S")) {
                if (onSaveScene) onSaveScene();
            }
            if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S")) {
                if (onSaveSceneAs) onSaveSceneAs();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                if (onExit) onExit();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Viewport", nullptr, &m_Config.ShowViewport);
            ImGui::MenuItem("Hierarchy", nullptr, &m_Config.ShowHierarchy);
            ImGui::MenuItem("Inspector", nullptr, &m_Config.ShowInspector);
            ImGui::MenuItem("Console", nullptr, &m_Config.ShowConsole);
            ImGui::MenuItem("Performance", nullptr, &m_Config.ShowPerformance);
            ImGui::MenuItem("Render Graph", nullptr, &m_Config.ShowRenderGraph);
            ImGui::MenuItem("Shader Workbench", nullptr, &m_Config.ShowShaderWorkbench);
            ImGui::Separator();
            ImGui::MenuItem("Style Profiles", nullptr, &m_Config.ShowStyleProfiles);
            ImGui::MenuItem("Pyro & Cloud Lab", nullptr, &m_Config.ShowPyroLab);
            ImGui::MenuItem("Learning Mode", nullptr, &m_Config.ShowLearningMode);
            ImGui::MenuItem("AI Assistant", nullptr, &m_Config.ShowAIAssistant);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Workspace")) {
            if (ImGui::MenuItem("Minimal Scene (Clean)")) {
                m_Config.ShowViewport        = true;
                m_Config.ShowHierarchy       = true;
                m_Config.ShowInspector       = true;
                m_Config.ShowConsole         = true;
                m_Config.ShowPerformance     = false;
                m_Config.ShowRenderGraph     = false;
                m_Config.ShowShaderWorkbench = false;
                m_Config.ShowStyleProfiles   = false;
                m_Config.ShowPyroLab         = false;
                m_Config.ShowLearningMode    = false;
                m_Config.ShowAIAssistant     = false;
            }
            if (ImGui::MenuItem("VFX & Pyro Lab")) {
                m_Config.ShowViewport        = true;
                m_Config.ShowHierarchy       = true;
                m_Config.ShowInspector       = true;
                m_Config.ShowPyroLab         = true;
                m_Config.ShowStyleProfiles   = true;
                m_Config.ShowRenderGraph     = true;
                m_Config.ShowShaderWorkbench = true;
                m_Config.ShowConsole         = true;
                m_Config.ShowPerformance     = false;
                m_Config.ShowLearningMode    = false;
                m_Config.ShowAIAssistant     = false;
            }
            if (ImGui::MenuItem("Full Workbench (All Panels)")) {
                m_Config.ShowViewport        = true;
                m_Config.ShowHierarchy       = true;
                m_Config.ShowInspector       = true;
                m_Config.ShowConsole         = true;
                m_Config.ShowPerformance     = true;
                m_Config.ShowRenderGraph     = true;
                m_Config.ShowShaderWorkbench = true;
                m_Config.ShowStyleProfiles   = true;
                m_Config.ShowPyroLab         = true;
                m_Config.ShowLearningMode    = true;
                m_Config.ShowAIAssistant     = true;
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About LAEEB Engine...")) {
                m_ShowAboutModal = true;
            }
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    DrawAboutModal();
}

void EditorLayout::DrawAboutModal() {
    if (m_ShowAboutModal) {
        ImGui::OpenPopup("About LAEEB Engine");
    }

    if (ImGui::BeginPopupModal("About LAEEB Engine", &m_ShowAboutModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "LAEEB Engine v1.0.0");
        ImGui::Text("Real-Time 3D Game Engine, Volumetrics & Neural Motion Lab");
        ImGui::Separator();
        ImGui::Text("Renderer: DirectX 11 + HLSL SM 5.0 (GGX PBR, ACES, 2048px Shadows, Sky)");
        ImGui::Text("VFX: GPU 3D Pyro Fluid Compute + Volumetric Raymarching + Embers");
        ImGui::Text("AI & Simulation: Shared Neural Motion (PD + C++ MLP) & MAgArRO");
        ImGui::Text("Editor: Pro Dark Docking UI, 3D Gizmos, Fly Camera, Scene Save/Load");
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Close", ImVec2(120, 0))) {
            m_ShowAboutModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void EditorLayout::EndDockSpace() {
    ImGui::End();
}

} // namespace LAEEB::Editor
