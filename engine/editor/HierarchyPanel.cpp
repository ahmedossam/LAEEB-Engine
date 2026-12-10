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
        if (ImGui::BeginMenu("Physics (Jolt Rigid Bodies)")) {
            if (ImGui::MenuItem("Dynamic Physics Cube")) {
                auto e = m_Scene->CreateEntity("PhysicsCube");
                e.AddComponent<MeshRendererComponent>("cube");
                e.AddComponent<MaterialComponent>(glm::vec4(0.25f, 0.78f, 0.92f, 1.0f), 0.35f, 0.3f);
                e.AddComponent<RigidBodyComponent>();
                e.GetComponent<TransformComponent>().Translation = { 0.0f, 4.5f, 2.0f };
                m_Selected = e.GetID();
            }
            if (ImGui::MenuItem("Dynamic Physics Sphere")) {
                auto e = m_Scene->CreateEntity("PhysicsSphere");
                e.AddComponent<MeshRendererComponent>("sphere");
                e.AddComponent<MaterialComponent>(glm::vec4(0.95f, 0.62f, 0.22f, 1.0f), 0.25f, 0.6f);
                e.AddComponent<RigidBodyComponent>();
                e.GetComponent<TransformComponent>().Translation = { 0.4f, 5.5f, 2.0f };
                m_Selected = e.GetID();
            }
            if (ImGui::MenuItem("Spawn Jolt Physics Tower (5 Cubes)")) {
                for (int i = 0; i < 5; ++i) {
                    auto e = m_Scene->CreateEntity("TowerCube_" + std::to_string(i + 1));
                    e.AddComponent<MeshRendererComponent>("cube");
                    e.AddComponent<MaterialComponent>(glm::vec4(0.22f + i * 0.14f, 0.72f - i * 0.08f, 0.90f - i * 0.12f, 1.0f), 0.35f, 0.35f);
                    e.AddComponent<RigidBodyComponent>();
                    e.GetComponent<TransformComponent>().Translation = { -3.2f, 0.6f + i * 1.15f, 1.8f };
                    m_Selected = e.GetID();
                }
            }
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
        ImGui::Separator();
        if (ImGui::BeginMenu("Import .OBJ Mesh...")) {
            ImGui::InputText("##ObjPath", m_ObjPathBuf, sizeof(m_ObjPathBuf));
            if (ImGui::Button("Load & Spawn") && m_OnImportObj) {
                std::string key;
                if (m_OnImportObj(m_ObjPathBuf, key)) {
                    auto e = m_Scene->CreateEntity(key);
                    e.AddComponent<MeshRendererComponent>(key);
                    e.AddComponent<MaterialComponent>(glm::vec4(0.82f, 0.85f, 0.90f, 1.0f), 0.35f, 0.25f);
                    e.GetComponent<TransformComponent>().Translation = { 0.0f, 0.5f, 0.0f };
                    m_Selected = e.GetID();
                    m_ImportStatus = "Imported: " + key;
                    ImGui::CloseCurrentPopup();
                } else {
                    m_ImportStatus = "Failed to load OBJ (check path).";
                }
            }
            if (!m_ImportStatus.empty()) ImGui::TextDisabled("%s", m_ImportStatus.c_str());
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("Delete") && m_Selected != NullEntity) {
        m_Scene->DestroyEntity(Entity(m_Selected, m_Scene.get()));
        m_Selected = NullEntity;
    }

    // Keyboard shortcuts: Delete selected entity or Ctrl+D to duplicate
    if (ImGui::IsWindowFocused() && m_Selected != NullEntity) {
        if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
            m_Scene->DestroyEntity(Entity(m_Selected, m_Scene.get()));
            m_Selected = NullEntity;
        } else if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D)) {
            auto& reg = m_Scene->GetRegistry();
            std::string name = reg.Has<TagComponent>(m_Selected) ? reg.Get<TagComponent>(m_Selected).Tag + " Copy" : "Entity Copy";
            auto copy = m_Scene->CreateEntity(name);
            if (reg.Has<TransformComponent>(m_Selected)) {
                auto tc = reg.Get<TransformComponent>(m_Selected);
                tc.Translation.x += 1.2f;
                copy.GetComponent<TransformComponent>() = tc;
            }
            if (reg.Has<MeshRendererComponent>(m_Selected)) copy.AddComponent<MeshRendererComponent>(reg.Get<MeshRendererComponent>(m_Selected));
            if (reg.Has<MaterialComponent>(m_Selected))     copy.AddComponent<MaterialComponent>(reg.Get<MaterialComponent>(m_Selected));
            m_Selected = copy.GetID();
        }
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
        else if (reg.Has<RigidBodyComponent>(id))    iconType = Icons::EntityIconType::Physics;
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
