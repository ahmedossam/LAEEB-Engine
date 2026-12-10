#include "ViewportPanel.h"
#include "EditorIcons.h"
#include "engine/audio/SoundEngine.h"
#include "engine/core/Log.h"
#include "engine/scene/Scene.h"
#include "engine/scene/Components.h"
#include "engine/scene/PyroVolumeComponent.h"

#include <imgui.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <cstdio>

namespace LAEEB::Editor {

ViewportPanel::ViewportPanel(DX11OffscreenViewport* offscreen, DX11SceneRenderer* scene, OrbitCamera* camera)
    : m_Offscreen(offscreen), m_Scene(scene), m_Camera(camera) {}

void ViewportPanel::OnRender(ID3D11DeviceContext* ctx, float elapsedTime) {
    if (!ctx || !m_Offscreen || !m_Offscreen->IsValid() || !m_Scene || !m_Camera) return;

    float aspect = (m_Offscreen->GetHeight() > 0)
        ? static_cast<float>(m_Offscreen->GetWidth()) / static_cast<float>(m_Offscreen->GetHeight())
        : 1.777f;

    glm::mat4 viewProj = m_Camera->GetProjectionMatrix(aspect) * m_Camera->GetViewMatrix();
    m_Scene->SetCameraPosition(m_Camera->GetPosition());

    // Sync directional light from ECS scene if present
    if (m_EcsScene) {
        auto& reg = m_EcsScene->GetRegistry();
        if (auto* lightPool = reg.GetPool<LightComponent>()) {
            for (auto& [id, light] : *lightPool) {
                if (light.Type == LightType::Directional) {
                    glm::vec3 dir{ -0.45f, -0.82f, -0.35f };
                    if (reg.Has<TransformComponent>(id)) {
                        glm::mat4 rot = reg.Get<TransformComponent>(id).GetTransform();
                        glm::vec3 fwd = glm::normalize(glm::vec3(rot * glm::vec4(0.0f, -1.0f, -0.5f, 0.0f)));
                        if (glm::length(fwd) > 0.001f) dir = fwd;
                    }
                    m_LastLightDir       = dir;
                    m_LastLightIntensity = light.Intensity;
                    m_Scene->SetDirectionalLight(dir, light.Intensity);
                    break;
                }
            }
        }
    }

    // Dynamic flickering Fire Point Light emitted from active PyroCloudVolume!
    if (m_EcsScene) {
        auto& reg = m_EcsScene->GetRegistry();
        if (auto* pyroPool = reg.GetPool<PyroVolumeComponent>()) {
            for (auto& [id, pvc] : *pyroPool) {
                glm::vec3 firePos = (pvc.BoxMin + pvc.BoxMax) * 0.5f;
                if (reg.Has<TransformComponent>(id)) {
                    firePos += reg.Get<TransformComponent>(id).Translation;
                }
                firePos.y = pvc.BoxMin.y + (pvc.BoxMax.y - pvc.BoxMin.y) * 0.35f;
                float flicker = 1.9f + 0.45f * std::sin(elapsedTime * 11.3f) * std::cos(elapsedTime * 7.1f);
                m_Scene->SetPointLight(firePos, 9.5f, { 1.0f, 0.48f, 0.12f }, flicker * pvc.TemperatureScale);
                break;
            }
        }
    }

    // --- 1. Directional 2048x2048 Shadow Depth Pass ---
    m_Scene->BeginShadowPass();
    if (m_EcsScene) {
        auto& reg = m_EcsScene->GetRegistry();
        if (auto* meshPool = reg.GetPool<MeshRendererComponent>()) {
            for (auto& [id, mc] : *meshPool) {
                if (!mc.CastShadows) continue;
                glm::mat4 model = reg.Has<TransformComponent>(id) ? reg.Get<TransformComponent>(id).GetTransform() : glm::mat4(1.0f);
                std::string key = mc.MeshPath;
                if (key == "builtin://cube") key = "cube";
                else if (key == "builtin://sphere") key = "sphere";
                if (key != "grid" && key != "builtin://grid") {
                    m_Scene->DrawShadow(key, model);
                }
            }
        }
    }
    if (m_Humanoid && m_ShowHumanoid) {
        const auto& joints = m_Humanoid->GetJoints();
        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            m_Scene->DrawShadow(i == (size_t)HumanoidJoint::Head ? "sphere" : "capsule", joints[i].WorldBoneMatrix);
        }
    }
    if (m_Game) m_Game->RenderShadows(m_Scene);
    m_Scene->EndShadowPass();

    // --- 2. Main Offscreen Color + Depth Pass ---
    m_Offscreen->BindAndClear(ctx, 0.05f, 0.07f, 0.12f, 1.0f);
    m_Scene->ResetFrameStats();

    // Atmospheric Sky Gradient + Sun Disc
    m_Scene->DrawSky(viewProj);

    // Floor grid
    m_Scene->Draw("grid", glm::mat4(1.0f), { 0.28f, 0.30f, 0.35f, 1.0f }, viewProj, elapsedTime);

    // Draw ECS entities
    if (m_EcsScene) {
        auto& reg = m_EcsScene->GetRegistry();
        if (auto* meshPool = reg.GetPool<MeshRendererComponent>()) {
            for (auto& [id, mc] : *meshPool) {
                glm::mat4 model = glm::mat4(1.0f);
                if (reg.Has<TransformComponent>(id)) {
                    model = reg.Get<TransformComponent>(id).GetTransform();
                }

                glm::vec4 color = { 0.85f, 0.55f, 0.25f, 1.0f };
                std::string meshKey = mc.MeshPath;
                if (meshKey == "builtin://cube" || meshKey == "cube") {
                    meshKey = "cube";
                    color = { 0.88f, 0.44f, 0.20f, 1.0f };
                } else if (meshKey == "builtin://sphere" || meshKey == "sphere") {
                    meshKey = "sphere";
                    color = { 0.30f, 0.60f, 0.90f, 1.0f };
                } else if (meshKey == "cylinder") {
                    color = { 0.32f, 0.78f, 0.56f, 1.0f };
                } else if (meshKey == "cone") {
                    color = { 0.92f, 0.72f, 0.24f, 1.0f };
                } else if (meshKey == "torus") {
                    color = { 0.74f, 0.42f, 0.88f, 1.0f };
                } else if (meshKey == "capsule") {
                    color = { 0.84f, 0.88f, 0.94f, 1.0f };
                } else if (meshKey == "builtin://grid" || meshKey == "grid") {
                    meshKey = "grid";
                    color = { 0.35f, 0.35f, 0.38f, 1.0f };
                }

                // Per-entity MaterialComponent override
                float metallic = 0.08f;
                float roughOv  = -1.0f;
                float emissive = 0.0f;
                if (reg.Has<MaterialComponent>(id)) {
                    const auto& mat = reg.Get<MaterialComponent>(id);
                    color    = mat.AlbedoColor;
                    metallic = mat.Metallic;
                    roughOv  = mat.Roughness;
                    emissive = mat.EmissiveStrength;
                }

                m_Scene->Draw(meshKey, model, color, viewProj, elapsedTime, metallic, roughOv, emissive);
            }
        }
    }

    // Draw articulated Shared Neural Motion humanoid (Milestones 1 & 2)
    if (m_Humanoid && m_ShowHumanoid) {
        const auto& joints = m_Humanoid->GetJoints();
        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            const auto& j = joints[i];
            glm::vec4 col = { 0.76f, 0.82f, 0.90f, 1.0f };
            std::string prim = "capsule";

            if (i == (size_t)HumanoidJoint::Pelvis || i == (size_t)HumanoidJoint::Torso) {
                col = { 0.24f, 0.56f, 0.82f, 1.0f };
            } else if (i == (size_t)HumanoidJoint::Head) {
                prim = "sphere";
                col  = { 0.90f, 0.78f, 0.66f, 1.0f };
            } else if (i == (size_t)HumanoidJoint::LeftFoot) {
                col = m_Humanoid->HasLeftFootContact() ? glm::vec4(0.25f, 0.85f, 0.45f, 1.0f)
                                                       : glm::vec4(0.88f, 0.45f, 0.28f, 1.0f);
            } else if (i == (size_t)HumanoidJoint::RightFoot) {
                col = m_Humanoid->HasRightFootContact() ? glm::vec4(0.25f, 0.85f, 0.45f, 1.0f)
                                                        : glm::vec4(0.88f, 0.45f, 0.28f, 1.0f);
            }
            m_Scene->Draw(prim, j.WorldBoneMatrix, col, viewProj, elapsedTime);
        }
    }

    // Draw Pyro Arena mini-game orbs & Milestone 5 companion humanoids
    if (m_Game) {
        m_Game->RenderObjects(m_Scene, viewProj, elapsedTime);
    }
}

void ViewportPanel::OnRenderPyro(float hgAnisotropy, int styleOverride, int activeStylePreset) {
    if (!m_Pyro || !m_Pyro->IsReady() || !m_Offscreen || !m_Offscreen->IsValid() || !m_Camera) return;

    float aspect = (m_Offscreen->GetHeight() > 0)
        ? static_cast<float>(m_Offscreen->GetWidth()) / static_cast<float>(m_Offscreen->GetHeight())
        : 1.777f;
    glm::mat4 viewProj = m_Camera->GetProjectionMatrix(aspect) * m_Camera->GetViewMatrix();

    PyroRenderSettings settings;
    settings.HGAnisotropy = hgAnisotropy;
    settings.StyleMode    = (styleOverride >= 0) ? styleOverride : activeStylePreset;

    bool renderedAny = false;
    if (m_EcsScene) {
        auto& reg = m_EcsScene->GetRegistry();
        if (auto* pyroPool = reg.GetPool<PyroVolumeComponent>()) {
            for (auto& [id, pvc] : *pyroPool) {
                glm::vec3 offset{ 0.0f };
                glm::vec3 scale{ 1.0f };
                if (reg.Has<TransformComponent>(id)) {
                    const auto& tc = reg.Get<TransformComponent>(id);
                    offset = tc.Translation;
                    scale  = tc.Scale;
                }
                settings.BoxMin           = pvc.BoxMin * scale + offset;
                settings.BoxMax           = pvc.BoxMax * scale + offset;
                settings.DensityScale     = pvc.DensityScale;
                settings.TemperatureScale = pvc.TemperatureScale;
                settings.AbsorptionCoeff  = pvc.AbsorptionCoeff;
                settings.ScatteringCoeff  = pvc.ScatteringCoeff;
                if (styleOverride < 0 && pvc.Style != PyroVolumeStyle::RealisticSmoke) {
                    if (pvc.Style == PyroVolumeStyle::StylizedInk)    settings.StyleMode = 3;
                    else if (pvc.Style == PyroVolumeStyle::ToonCloud) settings.StyleMode = 1;
                    else                                              settings.StyleMode = 0;
                }

                m_Pyro->Render(viewProj, m_Camera->GetPosition(), m_LastLightDir, m_LastLightIntensity, settings);
                renderedAny = true;
            }
        }
    }

    if (!renderedAny) {
        m_Pyro->Render(viewProj, m_Camera->GetPosition(), m_LastLightDir, m_LastLightIntensity, settings);
    }
}

void ViewportPanel::OnRenderParticles() {
    if (!m_Particles || !m_Particles->IsReady() || !m_Offscreen || !m_Offscreen->IsValid() || !m_Camera) return;
    float aspect = (m_Offscreen->GetHeight() > 0)
        ? static_cast<float>(m_Offscreen->GetWidth()) / static_cast<float>(m_Offscreen->GetHeight())
        : 1.777f;
    glm::mat4 view = m_Camera->GetViewMatrix();
    glm::mat4 vp   = m_Camera->GetProjectionMatrix(aspect) * view;
    m_Particles->Render(vp, view);
}

void ViewportPanel::DrawUI() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Viewport", nullptr,
                 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    m_Focused = ImGui::IsWindowFocused();
    m_Hovered = ImGui::IsWindowHovered();

    // Modern studio toolbar inside Viewport with custom vector icons
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.07f, 0.08f, 0.10f, 1.00f));
    ImGui::BeginChild("##ViewportToolbar", ImVec2(0, 38), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPos(ImVec2(10, 7));

    if (m_IsPlaying) {
        if (!*m_IsPlaying) {
            if (Icons::PlayButton("##PlayBtn", 24.0f, false)) {
                *m_IsPlaying = true;
            }
        } else {
            if (Icons::PauseButton("##PauseBtn", 24.0f)) {
                *m_IsPlaying = false;
            }
        }
        ImGui::SameLine(0.0f, 4.0f);
        if (Icons::StopButton("##StopBtn", 24.0f)) {
            *m_IsPlaying = false;
            if (m_Game) m_Game->StopGame();
            if (m_OnStop) m_OnStop();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
    }

    if (m_Game) {
        bool gameOn = m_Game->IsActive();
        ImGui::PushStyleColor(ImGuiCol_Button, gameOn ? ImVec4(0.75f, 0.35f, 0.10f, 1.0f) : ImVec4(0.18f, 0.24f, 0.34f, 1.0f));
        if (ImGui::SmallButton(gameOn ? "Exit Pyro Arena" : "Play Pyro Arena")) {
            if (gameOn) {
                m_Game->StopGame();
            } else {
                if (m_IsPlaying) *m_IsPlaying = true;
                m_Game->StartGame(m_Humanoid);
            }
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        bool multiH = m_Game->IsMultiHumanoidDemo();
        if (ImGui::Checkbox("3 Humanoids", &multiH)) {
            m_Game->SetMultiHumanoidDemo(multiH);
        }
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
    }

    if (m_Scene) {
        // Gizmo mode quick-switcher (W = Move, E = Rotate, R = Scale)
        auto gizBtn = [&](const char* lbl, int mode) {
            bool act = (m_GizmoMode == mode);
            ImGui::PushStyleColor(ImGuiCol_Button, act ? ImVec4(0.18f, 0.56f, 0.78f, 1.0f) : ImVec4(0.14f, 0.16f, 0.20f, 1.0f));
            if (ImGui::SmallButton(lbl)) m_GizmoMode = mode;
            ImGui::PopStyleColor();
        };
        gizBtn("Move", 0); ImGui::SameLine(0.0f, 3.0f);
        gizBtn("Rot",  1); ImGui::SameLine(0.0f, 3.0f);
        gizBtn("Scl",  2); ImGui::SameLine();
        ImGui::TextDisabled("|"); ImGui::SameLine();

        bool wf = m_Scene->IsWireframe();
        if (ImGui::Checkbox("Wire", &wf)) {
            m_Scene->SetWireframe(wf);
        }
        ImGui::SameLine();
        bool muted = SoundEngine::IsMuted();
        if (ImGui::Checkbox("Mute", &muted)) {
            SoundEngine::SetMuted(muted);
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset View") && m_Camera) {
            m_Camera->Reset();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
        float fps = ImGui::GetIO().Framerate;
        float ms  = fps > 0.1f ? (1000.0f / fps) : 0.0f;
        ImGui::TextColored(ImVec4(0.35f, 0.82f, 0.96f, 1.0f), "DX11 + HLSL");
        ImGui::SameLine();
        ImGui::TextDisabled("| %s | %.0f FPS (%.1f ms)", m_GpuName.c_str(), fps, ms);
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImVec2 avail = ImGui::GetContentRegionAvail();
    uint32_t newW = avail.x > 0 ? static_cast<uint32_t>(avail.x) : 0;
    uint32_t newH = avail.y > 0 ? static_cast<uint32_t>(avail.y) : 0;

    if (newW >= 128 && newH >= 128 && (newW != m_Width || newH != m_Height)) {
        m_Width  = newW;
        m_Height = newH;
        m_Offscreen->Resize(m_Width, m_Height);
    }

    ImVec2 imgPos = ImGui::GetCursorScreenPos();
    if (newW > 0 && newH > 0 && m_Offscreen && m_Offscreen->IsValid()) {
        ImGui::Image(
            reinterpret_cast<ImTextureID>(m_Offscreen->GetImGuiTextureID()),
            avail
        );

        // Keyboard shortcuts when editing: W/E/R gizmos, F to Focus selected entity, RMB+WASD/QE fly camera
        if (m_Hovered && (!m_Game || !m_Game->IsActive())) {
            if (ImGui::IsMouseDown(1) && m_Camera) {
                float fwd = (ImGui::IsKeyDown(ImGuiKey_W) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(ImGuiKey_S) ? 1.0f : 0.0f);
                float rgt = (ImGui::IsKeyDown(ImGuiKey_D) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(ImGuiKey_A) ? 1.0f : 0.0f);
                float up  = (ImGui::IsKeyDown(ImGuiKey_E) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(ImGuiKey_Q) ? 1.0f : 0.0f);
                if (fwd != 0.0f || rgt != 0.0f || up != 0.0f) {
                    m_Camera->FlyMove(fwd, rgt, up, ImGui::GetIO().DeltaTime);
                }
            } else {
                if (ImGui::IsKeyPressed(ImGuiKey_W)) m_GizmoMode = 0;
                if (ImGui::IsKeyPressed(ImGuiKey_E)) m_GizmoMode = 1;
                if (ImGui::IsKeyPressed(ImGuiKey_R)) m_GizmoMode = 2;
                if (ImGui::IsKeyPressed(ImGuiKey_F) && m_EcsScene && m_SelectedEntity != NullEntity && m_Camera) {
                    auto& reg = m_EcsScene->GetRegistry();
                    if (reg.Has<TransformComponent>(m_SelectedEntity)) {
                        m_Camera->FocusOn(reg.Get<TransformComponent>(m_SelectedEntity).Translation, 4.5f);
                    }
                }
            }
        }

        // --- Interactive 3D Move / Rotate / Scale Gizmo for Selected Entity ---
        if (m_EcsScene && m_SelectedEntity != NullEntity && m_Camera && (!m_Game || !m_Game->IsActive())) {
            auto& reg = m_EcsScene->GetRegistry();
            if (reg.Has<TransformComponent>(m_SelectedEntity)) {
                auto& tc = reg.Get<TransformComponent>(m_SelectedEntity);
                float aspect = avail.y > 0.0f ? (avail.x / avail.y) : 1.777f;
                glm::mat4 vp = m_Camera->GetProjectionMatrix(aspect) * m_Camera->GetViewMatrix();

                auto project = [&](const glm::vec3& wp, ImVec2& out) -> bool {
                    glm::vec4 clip = vp * glm::vec4(wp, 1.0f);
                    if (clip.w <= 0.001f) return false;
                    glm::vec3 ndc = glm::vec3(clip) / clip.w;
                    out.x = imgPos.x + (ndc.x * 0.5f + 0.5f) * avail.x;
                    out.y = imgPos.y + (1.0f - (ndc.y * 0.5f + 0.5f)) * avail.y;
                    return true;
                };

                ImVec2 origin2D;
                if (project(tc.Translation, origin2D)) {
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    const glm::vec3 axes[3]  = { {1,0,0}, {0,1,0}, {0,0,1} };
                    const ImU32     cols[3]  = { IM_COL32(245,75,75,255), IM_COL32(75,225,105,255), IM_COL32(75,155,250,255) };
                    const char*     names[3] = { "X", "Y", "Z" };
                    ImVec2 mouse = ImGui::GetMousePos();

                    if (!ImGui::IsMouseDown(0)) m_GizmoDragAxis = -1;

                    for (int a = 0; a < 3; ++a) {
                        ImVec2 tip2D;
                        if (!project(tc.Translation + axes[a] * 1.15f, tip2D)) continue;

                        float distTip = std::hypot(mouse.x - tip2D.x, mouse.y - tip2D.y);
                        if (m_GizmoDragAxis < 0 && distTip < 15.0f && ImGui::IsMouseClicked(0)) {
                            m_GizmoDragAxis = a;
                        }

                        bool active = (m_GizmoDragAxis == a);
                        dl->AddLine(origin2D, tip2D, cols[a], active ? 4.0f : 2.6f);
                        if (m_GizmoMode == 2) {
                            dl->AddRectFilled(ImVec2(tip2D.x - 5.0f, tip2D.y - 5.0f), ImVec2(tip2D.x + 5.0f, tip2D.y + 5.0f), cols[a]);
                        } else {
                            dl->AddCircleFilled(tip2D, active ? 7.5f : 5.5f, cols[a]);
                        }
                        dl->AddText(ImVec2(tip2D.x + 8.0f, tip2D.y - 8.0f), cols[a], names[a]);

                        if (active && ImGui::IsMouseDragging(0)) {
                            ImVec2 delta = ImGui::GetIO().MouseDelta;
                            ImVec2 axis2D(tip2D.x - origin2D.x, tip2D.y - origin2D.y);
                            float axisLen = std::max(std::hypot(axis2D.x, axis2D.y), 10.0f);
                            float projMove = (delta.x * axis2D.x + delta.y * axis2D.y) / (axisLen * axisLen);
                            if (m_GizmoMode == 0) {
                                tc.Translation += axes[a] * (projMove * 1.15f);
                            } else if (m_GizmoMode == 1) {
                                tc.Rotation += axes[a] * (delta.x * 0.6f);
                            } else if (m_GizmoMode == 2) {
                                tc.Scale = glm::max(tc.Scale + axes[a] * (projMove * 1.0f), glm::vec3(0.1f));
                            }
                        }
                    }
                    dl->AddCircleFilled(origin2D, 4.5f, IM_COL32(255, 255, 255, 230));
                }
            }
        }

        // --- Viewport Click-to-Select (3D Ray-Sphere Picking) ---
        if (m_Hovered && m_GizmoDragAxis < 0 && ImGui::IsMouseClicked(0) && !ImGui::IsMouseDragging(0)
            && m_EcsScene && m_Camera && (!m_Game || !m_Game->IsActive())) {
            ImVec2 mouse = ImGui::GetMousePos();
            float nx = ((mouse.x - imgPos.x) / std::max(avail.x, 1.0f)) * 2.0f - 1.0f;
            float ny = 1.0f - ((mouse.y - imgPos.y) / std::max(avail.y, 1.0f)) * 2.0f;
            float aspect = avail.y > 0.0f ? (avail.x / avail.y) : 1.777f;
            glm::mat4 invVP = glm::inverse(m_Camera->GetProjectionMatrix(aspect) * m_Camera->GetViewMatrix());
            glm::vec4 nearW = invVP * glm::vec4(nx, ny, 0.0f, 1.0f);
            glm::vec4 farW  = invVP * glm::vec4(nx, ny, 1.0f, 1.0f);
            nearW /= nearW.w;
            farW  /= farW.w;
            glm::vec3 rayO = glm::vec3(nearW);
            glm::vec3 rayD = glm::normalize(glm::vec3(farW - nearW));

            EntityID bestID = NullEntity;
            float bestT = 1e9f;
            auto& reg = m_EcsScene->GetRegistry();
            if (auto* meshPool = reg.GetPool<MeshRendererComponent>()) {
                for (auto& [id, mc] : *meshPool) {
                    if (!reg.Has<TransformComponent>(id)) continue;
                    const auto& tc = reg.Get<TransformComponent>(id);
                    float rad = 0.75f * std::max({ tc.Scale.x, tc.Scale.y, tc.Scale.z });
                    glm::vec3 oc = rayO - tc.Translation;
                    float b = glm::dot(oc, rayD);
                    float c = glm::dot(oc, oc) - rad * rad;
                    float disc = b * b - c;
                    if (disc >= 0.0f) {
                        float t = -b - std::sqrt(disc);
                        if (t > 0.0f && t < bestT) { bestT = t; bestID = id; }
                    }
                }
            }
            if (bestID != NullEntity) {
                m_SelectedEntity = bestID;
                if (m_OnEntitySelected) m_OnEntitySelected(bestID);
            }
        }

        // Draw Pyro Arena Game HUD if active
        if (m_Game && m_Game->IsActive()) {
            m_Game->DrawHUD(imgPos.x, imgPos.y, avail.x, avail.y, m_Humanoid);
        } else {
            // Subtle bottom-left navigation hint pill
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const char* hint = "LMB: Orbit / Drag Gizmo   RMB: Pan   Scroll: Zoom";
            ImVec2 hintSize = ImGui::CalcTextSize(hint);
            ImVec2 p0(imgPos.x + 12.0f, imgPos.y + avail.y - hintSize.y - 16.0f);
            ImVec2 p1(p0.x + hintSize.x + 16.0f, p0.y + hintSize.y + 8.0f);
            dl->AddRectFilled(p0, p1, IM_COL32(12, 14, 18, 175), 5.0f);
            dl->AddText(ImVec2(p0.x + 8.0f, p0.y + 4.0f), IM_COL32(175, 190, 210, 220), hint);
        }
    } else {
        ImGui::TextDisabled("Viewport initializing...");
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
