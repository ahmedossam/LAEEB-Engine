#include "HierarchyPanel.h"
#include "EditorIcons.h"
#include "engine/scene/Components.h"
#include "engine/scene/PyroVolumeComponent.h"
#include <imgui.h>
#include <cstdio>

namespace LAEEB::Editor {

HierarchyPanel::HierarchyPanel(std::shared_ptr<Scene> scene) : m_Scene(scene) {}

void HierarchyPanel::Draw() {
    ImGui::Begin("Hierarchy");

    if (!m_Scene) { ImGui::TextDisabled("No scene loaded."); ImGui::End(); return; }

    // Toolbar: + Create menu (Primitives, Lights, Pyro Volume) & Delete
    if (ImGui::Button("+ Create")) {
        ImGui::OpenPopup("CreateEntityPopup");
    }
    if (ImGui::BeginPopup("CreateEntityPopup")) {
        auto spawnPrimitive = [&](const char* name, const char* meshKey) {
            auto e = m_Scene->CreateEntity(name);
            e.AddComponent<MeshRendererComponent>(meshKey);
            e.GetComponent<TransformComponent>().Translation = { 0.0f, 0.5f, 0.0f };
            m_Selected = e.GetID();
        };

        if (ImGui::BeginMenu("3D Primitives")) {
            if (ImGui::MenuItem("Cube"))     spawnPrimitive("Cube", "cube");
            if (ImGui::MenuItem("Sphere"))   spawnPrimitive("Sphere", "sphere");
            if (ImGui::MenuItem("Cylinder")) spawnPrimitive("Cylinder", "cylinder");
            if (ImGui::MenuItem("Cone"))     spawnPrimitive("Cone", "cone");
            if (ImGui::MenuItem("Torus"))    spawnPrimitive("Torus", "torus");
            if (ImGui::MenuItem("Capsule"))  spawnPrimitive("Capsule", "capsule");
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Pyro Volume")) {
            auto e = m_Scene->CreateEntity("PyroVolume");
            e.AddComponent<PyroVolumeComponent>();
            m_Selected = e.GetID();
        }
        if (ImGui::MenuItem("Directional Light")) {
            auto e = m_Scene->CreateEntity("Light");
            e.AddComponent<LightComponent>();
            m_Selected = e.GetID();
        }
        if (ImGui::MenuItem("Empty Entity")) {
            auto e = m_Scene->CreateEntity("EmptyEntity");
            m_Selected = e.GetID();
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("Delete") && m_Selected != NullEntity) {
        m_Scene->DestroyEntity(Entity(m_Selected, m_Scene.get()));
        m_Selected = NullEntity;
    }
    ImGui::Separator();

    auto* pool = m_Scene->GetRegistry().GetPool<TagComponent>();
    if (!pool) { ImGui::End(); return; }

    for (auto& [id, tag] : *pool) {
        bool selected = (id == m_Selected);
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Leaf
                                 | ImGuiTreeNodeFlags_SpanAvailWidth
                                 | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        if (selected) flags |= ImGuiTreeNodeFlags_Selected;

        Icons::EntityIconType iconType = Icons::EntityIconType::Default;
        auto& reg = m_Scene->GetRegistry();
        if (reg.Has<CameraComponent>(id))            iconType = Icons::EntityIconType::Camera;
        else if (reg.Has<LightComponent>(id))        iconType = Icons::EntityIconType::Light;
        else if (reg.Has<PyroVolumeComponent>(id))   iconType = Icons::EntityIconType::Pyro;
        else if (reg.Has<MeshRendererComponent>(id)) iconType = Icons::EntityIconType::Mesh;

        Icons::DrawEntityIcon(iconType, 14.0f);
        ImGui::SameLine(0.0f, 4.0f);

        char label[128];
        snprintf(label, sizeof(label), "%s##%u", tag.Tag.c_str(), id);
        ImGui::TreeNodeEx(label, flags);

        if (ImGui::IsItemClicked())
            m_Selected = id;

        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Delete")) {
                m_Scene->DestroyEntity(Entity(id, m_Scene.get()));
                if (m_Selected == id) m_Selected = NullEntity;
            }
            ImGui::EndPopup();
        }
    }

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(0) && !ImGui::IsAnyItemHovered())
        m_Selected = NullEntity;

    ImGui::End();
}

} // namespace LAEEB::Editor
