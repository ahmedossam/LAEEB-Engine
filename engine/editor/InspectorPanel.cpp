#include "InspectorPanel.h"
#include "engine/scene/Components.h"
#include "engine/scene/PyroVolumeComponent.h"
#include "engine/core/Log.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <glm.hpp>
#include <gtc/type_ptr.hpp>

namespace LAEEB::Editor {

static void DrawVec3Control(const std::string& label, glm::vec3& values, float resetValue = 0.0f, float columnWidth = 100.0f) {
    ImGui::PushID(label.c_str());

    ImGui::Columns(2);
    ImGui::SetColumnWidth(0, columnWidth);
    ImGui::Text("%s", label.c_str());
    ImGui::NextColumn();

    ImGui::PushMultiItemsWidths(3, ImGui::CalcItemWidth());
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

    float lineHeight = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
    ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };

    // X
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{ 0.8f, 0.1f, 0.15f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{ 0.9f, 0.2f, 0.2f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{ 0.8f, 0.1f, 0.15f, 1.0f });
    if (ImGui::Button("X", buttonSize))
        values.x = resetValue;
    ImGui::PopStyleColor(3);

    ImGui::SameLine();
    ImGui::DragFloat("##X", &values.x, 0.1f, 0.0f, 0.0f, "%.2f");
    ImGui::PopItemWidth();
    ImGui::SameLine();

    // Y
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{ 0.2f, 0.7f, 0.2f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{ 0.3f, 0.8f, 0.3f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{ 0.2f, 0.7f, 0.2f, 1.0f });
    if (ImGui::Button("Y", buttonSize))
        values.y = resetValue;
    ImGui::PopStyleColor(3);

    ImGui::SameLine();
    ImGui::DragFloat("##Y", &values.y, 0.1f, 0.0f, 0.0f, "%.2f");
    ImGui::PopItemWidth();
    ImGui::SameLine();

    // Z
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{ 0.1f, 0.25f, 0.8f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{ 0.2f, 0.35f, 0.9f, 1.0f });
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{ 0.1f, 0.25f, 0.8f, 1.0f });
    if (ImGui::Button("Z", buttonSize))
        values.z = resetValue;
    ImGui::PopStyleColor(3);

    ImGui::SameLine();
    ImGui::DragFloat("##Z", &values.z, 0.1f, 0.0f, 0.0f, "%.2f");
    ImGui::PopItemWidth();

    ImGui::PopStyleVar();
    ImGui::Columns(1);
    ImGui::PopID();
}

InspectorPanel::InspectorPanel(std::shared_ptr<Scene> scene)
    : m_Scene(scene) {}

void InspectorPanel::Draw(EntityID selected) {
    ImGui::Begin("Inspector");

    if (!m_Scene || selected == NullEntity) {
        ImGui::TextDisabled("No entity selected.");
        ImGui::End();
        return;
    }

    auto& reg = m_Scene->GetRegistry();

    // Tag / Name
    if (reg.Has<TagComponent>(selected)) {
        auto& tag = reg.Get<TagComponent>(selected);
        char buffer[256];
        memset(buffer, 0, sizeof(buffer));
        strncpy_s(buffer, tag.Tag.c_str(), sizeof(buffer) - 1);
        if (ImGui::InputText("##Tag", buffer, sizeof(buffer))) {
            tag.Tag = std::string(buffer);
        }
    }

    ImGui::SameLine();
    ImGui::PushItemWidth(-1);

    if (ImGui::Button("+ Add Component"))
        ImGui::OpenPopup("AddComponentPopup");

    if (ImGui::BeginPopup("AddComponentPopup")) {
        if (!reg.Has<MeshRendererComponent>(selected)) {
            if (ImGui::MenuItem("Mesh Renderer")) {
                reg.Emplace<MeshRendererComponent>(selected, "cube");
                ImGui::CloseCurrentPopup();
            }
        }
        if (!reg.Has<LightComponent>(selected)) {
            if (ImGui::MenuItem("Light")) {
                reg.Emplace<LightComponent>(selected);
                ImGui::CloseCurrentPopup();
            }
        }
        if (!reg.Has<CameraComponent>(selected)) {
            if (ImGui::MenuItem("Camera")) {
                reg.Emplace<CameraComponent>(selected);
                ImGui::CloseCurrentPopup();
            }
        }
        if (!reg.Has<PyroVolumeComponent>(selected)) {
            if (ImGui::MenuItem("Pyro Volumetric Cloud")) {
                reg.Emplace<PyroVolumeComponent>(selected);
                ImGui::CloseCurrentPopup();
            }
        }
        if (!reg.Has<MaterialComponent>(selected)) {
            if (ImGui::MenuItem("PBR Material")) {
                reg.Emplace<MaterialComponent>(selected);
                ImGui::CloseCurrentPopup();
            }
        }
        if (!reg.Has<RigidBodyComponent>(selected)) {
            if (ImGui::MenuItem("Jolt Rigid Body (Physics)")) {
                reg.Emplace<RigidBodyComponent>(selected);
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopItemWidth();

    ImGui::Separator();

    // Components
    DrawTransform(selected);
    DrawMeshRenderer(selected);
    if (reg.Has<MaterialComponent>(selected)) {
        if (ImGui::CollapsingHeader("PBR Material", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& mat = reg.Get<MaterialComponent>(selected);
            ImGui::ColorEdit4("Albedo Color", glm::value_ptr(mat.AlbedoColor));
            ImGui::SliderFloat("Roughness", &mat.Roughness, 0.05f, 1.0f, "%.2f");
            ImGui::SliderFloat("Metallic",  &mat.Metallic,  0.0f,  1.0f, "%.2f");
            ImGui::SliderFloat("Emissive",  &mat.EmissiveStrength, 0.0f, 3.0f, "%.2f");
            if (ImGui::Button("Remove Component##Mat")) {
                reg.Remove<MaterialComponent>(selected);
            }
        }
    }
    DrawLight(selected);
    DrawCamera(selected);
    DrawPyroVolume(selected);
    if (reg.Has<RigidBodyComponent>(selected)) {
        if (ImGui::CollapsingHeader("Jolt Rigid Body (Physics)", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& rb = reg.Get<RigidBodyComponent>(selected);
            ImGui::Checkbox("Static / Kinematic", &rb.IsKinematic);
            ImGui::SliderFloat("Mass (kg)", &rb.Mass, 0.5f, 200.0f, "%.1f");
            ImGui::TextDisabled("Velocity: (%.2f, %.2f, %.2f)", rb.Velocity.x, rb.Velocity.y, rb.Velocity.z);
            if (ImGui::Button("Remove Component##RB")) {
                reg.Remove<RigidBodyComponent>(selected);
            }
        }
    }

    ImGui::End();
}

void InspectorPanel::DrawTransform(EntityID id) {
    auto& reg = m_Scene->GetRegistry();
    if (!reg.Has<TransformComponent>(id)) return;

    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& tc = reg.Get<TransformComponent>(id);
        DrawVec3Control("Translation", tc.Translation);
        DrawVec3Control("Rotation", tc.Rotation);
        DrawVec3Control("Scale", tc.Scale, 1.0f);
    }
}

void InspectorPanel::DrawMeshRenderer(EntityID id) {
    auto& reg = m_Scene->GetRegistry();
    if (!reg.Has<MeshRendererComponent>(id)) return;

    bool open = ImGui::CollapsingHeader("Mesh Renderer", ImGuiTreeNodeFlags_DefaultOpen);
    if (open) {
        auto& mc = reg.Get<MeshRendererComponent>(id);
        const char* meshOptions[] = { "cube", "sphere", "cylinder", "cone", "torus", "capsule", "grid" };
        int currentItem = 0;
        if (mc.MeshPath == "sphere" || mc.MeshPath == "builtin://sphere")     currentItem = 1;
        else if (mc.MeshPath == "cylinder")                                   currentItem = 2;
        else if (mc.MeshPath == "cone")                                       currentItem = 3;
        else if (mc.MeshPath == "torus")                                      currentItem = 4;
        else if (mc.MeshPath == "capsule")                                    currentItem = 5;
        else if (mc.MeshPath == "grid" || mc.MeshPath == "builtin://grid")    currentItem = 6;

        if (ImGui::Combo("Mesh Primitive", &currentItem, meshOptions, IM_ARRAYSIZE(meshOptions))) {
            mc.MeshPath = meshOptions[currentItem];
        }

        ImGui::Checkbox("Cast Shadows", &mc.CastShadows);

        if (ImGui::Button("Remove Component##Mesh")) {
            reg.Remove<MeshRendererComponent>(id);
        }
    }
}

void InspectorPanel::DrawLight(EntityID id) {
    auto& reg = m_Scene->GetRegistry();
    if (!reg.Has<LightComponent>(id)) return;

    bool open = ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen);
    if (open) {
        auto& lc = reg.Get<LightComponent>(id);
        const char* lightTypes[] = { "Directional", "Point", "Spot" };
        int currentType = static_cast<int>(lc.Type);
        if (ImGui::Combo("Type", &currentType, lightTypes, IM_ARRAYSIZE(lightTypes))) {
            lc.Type = static_cast<LightType>(currentType);
        }

        ImGui::ColorEdit3("Color", glm::value_ptr(lc.Color));
        ImGui::DragFloat("Intensity", &lc.Intensity, 0.1f, 0.0f, 100.0f, "%.2f");
        if (lc.Type != LightType::Directional) {
            ImGui::DragFloat("Range", &lc.Range, 0.1f, 0.1f, 100.0f, "%.1f");
        }

        if (ImGui::Button("Remove Component##Light")) {
            reg.Remove<LightComponent>(id);
        }
    }
}

void InspectorPanel::DrawCamera(EntityID id) {
    auto& reg = m_Scene->GetRegistry();
    if (!reg.Has<CameraComponent>(id)) return;

    bool open = ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen);
    if (open) {
        auto& cc = reg.Get<CameraComponent>(id);
        ImGui::DragFloat("FOV", &cc.FOV, 0.5f, 10.0f, 160.0f, "%.1f deg");
        ImGui::DragFloat("Near Clip", &cc.NearClip, 0.01f, 0.01f, 10.0f, "%.2f");
        ImGui::DragFloat("Far Clip", &cc.FarClip, 1.0f, 10.0f, 10000.0f, "%.0f");
        ImGui::Checkbox("Primary Camera", &cc.Primary);

        if (ImGui::Button("Remove Component##Camera")) {
            reg.Remove<CameraComponent>(id);
        }
    }
}

void InspectorPanel::DrawPyroVolume(EntityID id) {
    auto& reg = m_Scene->GetRegistry();
    if (!reg.Has<PyroVolumeComponent>(id)) return;

    bool open = ImGui::CollapsingHeader("Pyro Volumetric Cloud", ImGuiTreeNodeFlags_DefaultOpen);
    if (open) {
        auto& pvc = reg.Get<PyroVolumeComponent>(id);

        ImGui::TextDisabled("SCENE EMITTER PRESETS");
        if (ImGui::SmallButton("Campfire")) {
            pvc.EmitterMode     = PyroEmitterMode::Campfire;
            pvc.EmitterLocalPos = { 0.50f, 0.14f, 0.50f };
            pvc.EmitDirection   = { 0.0f, 1.0f, 0.0f };
            pvc.JetSpeed        = 2.6f;
            pvc.EmitterRadius   = 0.11f;
            pvc.EmitDensity     = 2.2f;
            pvc.EmitTemperature = 3.0f;
            pvc.EmitFuel        = 1.6f;
            pvc.ContinuousEmit  = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Slow Flamethrower")) {
            pvc.EmitterMode     = PyroEmitterMode::Flamethrower;
            pvc.EmitterLocalPos = { 0.16f, 0.35f, 0.50f };
            pvc.EmitDirection   = { 1.0f, 0.12f, 0.0f };
            pvc.JetSpeed        = 4.2f;
            pvc.EmitterRadius   = 0.08f;
            pvc.EmitDensity     = 1.6f;
            pvc.EmitTemperature = 4.2f;
            pvc.EmitFuel        = 2.4f;
            pvc.ContinuousEmit  = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Explosion")) {
            pvc.EmitterMode     = PyroEmitterMode::Explosion;
            pvc.EmitterLocalPos = { 0.50f, 0.28f, 0.50f };
            pvc.EmitDirection   = { 0.0f, 1.0f, 0.0f };
            pvc.JetSpeed        = 5.5f;
            pvc.EmitterRadius   = 0.22f;
            pvc.EmitDensity     = 3.8f;
            pvc.EmitTemperature = 4.8f;
            pvc.EmitFuel        = 2.8f;
            pvc.ContinuousEmit  = false;
            pvc.TriggerBurst    = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Cloud")) {
            pvc.EmitterMode     = PyroEmitterMode::RollingCloud;
            pvc.EmitterLocalPos = { 0.50f, 0.20f, 0.50f };
            pvc.EmitDirection   = { 0.0f, 1.0f, 0.0f };
            pvc.JetSpeed        = 1.2f;
            pvc.EmitterRadius   = 0.18f;
            pvc.EmitDensity     = 1.8f;
            pvc.EmitTemperature = 0.25f;
            pvc.EmitFuel        = 0.0f;
            pvc.ContinuousEmit  = true;
        }

        ImGui::Checkbox("Continuous Emit", &pvc.ContinuousEmit);
        ImGui::SameLine();
        if (ImGui::SmallButton("Fire Burst!")) {
            pvc.TriggerBurst = true;
        }

        ImGui::SliderFloat3("Nozzle Pos (0-1)", glm::value_ptr(pvc.EmitterLocalPos), 0.08f, 0.92f, "%.2f");
        ImGui::SliderFloat3("Emit Direction", glm::value_ptr(pvc.EmitDirection), -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Jet Speed", &pvc.JetSpeed, 0.0f, 10.0f, "%.2f");
        ImGui::SliderFloat("Nozzle Radius", &pvc.EmitterRadius, 0.03f, 0.30f, "%.2f");
        ImGui::SliderFloat("Emit Density", &pvc.EmitDensity, 0.1f, 5.0f, "%.2f");
        ImGui::SliderFloat("Emit Temperature", &pvc.EmitTemperature, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat("Emit Fuel", &pvc.EmitFuel, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat3("Wind Force", glm::value_ptr(pvc.Wind), -5.0f, 5.0f, "%.2f");

        ImGui::Separator();
        ImGui::DragFloat3("Box Min", glm::value_ptr(pvc.BoxMin), 0.1f);
        ImGui::DragFloat3("Box Max", glm::value_ptr(pvc.BoxMax), 0.1f);
        ImGui::SliderFloat("Density Scale", &pvc.DensityScale, 0.0f, 10.0f, "%.2f");
        ImGui::SliderFloat("Temperature Scale", &pvc.TemperatureScale, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat("Absorption Coeff", &pvc.AbsorptionCoeff, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat("Scattering Coeff", &pvc.ScatteringCoeff, 0.0f, 5.0f, "%.2f");

        const char* styleOptions[] = { "Realistic", "Ink Wash", "Toon Cloud", "Wildfire" };
        int currentStyle = static_cast<int>(pvc.Style);
        if (ImGui::Combo("Volume Style", &currentStyle, styleOptions, IM_ARRAYSIZE(styleOptions))) {
            pvc.Style = static_cast<PyroVolumeStyle>(currentStyle);
        }

        if (ImGui::Button("Remove Component##Pyro")) {
            reg.Remove<PyroVolumeComponent>(id);
        }
    }
}

} // namespace LAEEB::Editor
