// LAEEB Engine — Sandbox entry point
// DirectX 11 + HLSL Foundation with Editor Workbench, Render Graph, and Core Loop

#include "engine/core/Application.h"
#include "engine/core/EventBus.h"
#include "engine/core/LAEEBTime.h"
#include "engine/core/Log.h"
#include "engine/core/ProjectConfig.h"
#include "engine/platform/Window.h"
#include "engine/platform/ImGuiLayer.h"

#include "engine/renderer/backend/dx11/DX11Renderer.h"
#include "engine/renderer/backend/dx11/DX11OffscreenViewport.h"
#include "engine/renderer/backend/dx11/DX11SceneRenderer.h"
#include "engine/renderer/backend/dx11/DX11PyroRenderer.h"
#include "engine/renderer/backend/dx11/DX11ParticleRenderer.h"
#include "engine/assets/ObjLoader.h"
#include "engine/renderer/RenderGraph.h"
#include "engine/renderer/StyleProfile.h"

#include "engine/scene/Scene.h"
#include "engine/scene/Components.h"
#include "engine/scene/PrimitiveMesh.h"
#include "engine/scene/OrbitCamera.h"
#include "engine/scene/SceneSerializer.h"
#include "engine/scene/PyroVolumeComponent.h"

#include "engine/shader/ShaderCompiler.h"
#include "engine/simulation/PyroSolver.hpp"
#include "engine/learning/LearningModule.h"
#include "engine/automation/AIAssistant.h"

#include "engine/editor/HierarchyPanel.h"
#include "engine/editor/InspectorPanel.h"
#include "engine/editor/ViewportPanel.h"
#include "engine/editor/ConsolePanel.h"
#include "engine/editor/PerformancePanel.h"
#include "engine/editor/RenderGraphPanel.h"
#include "engine/editor/ShaderEditorPanel.h"
#include "engine/editor/StyleProfilePanel.h"
#include "engine/editor/PyroLabPanel.h"
#include "engine/editor/NeuralMotionPanel.h"
#include "engine/editor/MAgArROPanel.h"
#include "engine/editor/LearningPanel.h"
#include "engine/game/PyroArenaGame.h"
#include "engine/audio/SoundEngine.h"
#include "engine/physics/JoltPhysicsWorld.h"
#include "engine/editor/AIAssistantPanel.h"
#include "engine/editor/EditorLayout.h"

#include <imgui.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>

#include <iostream>
#include <memory>
#include <filesystem>

class SandboxApp : public LAEEB::Application {
public:
    SandboxApp() : LAEEB::Application("LAEEB Engine v1.0 - Real-Time 3D Engine (DX11 + HLSL)") {}

protected:
    void OnInit() override {
        LAEEB_LOG_INFO("=== LAEEB Engine Starting: DirectX 11 + HLSL Foundation ===");

        HWND hwnd = static_cast<HWND>(GetWindow().GetNativeWindow());
        m_Width   = GetWindow().GetWidth();
        m_Height  = GetWindow().GetHeight();

        m_Config.Load("laeeb_config.json");
        LAEEB::SoundEngine::Init();

        // --- DirectX 11 Renderer ---------------------------------------------
        m_Renderer = std::make_unique<LAEEB::DX11Renderer>(hwnd, m_Width, m_Height);

        // --- ImGui (Win32 + DX11 backend) ------------------------------------
        LAEEB::ImGuiLayer::InitDX11(hwnd, m_Renderer->GetDevice(), m_Renderer->GetDeviceContext());

        // --- Offscreen Viewport Target ---------------------------------------
        m_Offscreen = std::make_unique<LAEEB::DX11OffscreenViewport>(m_Renderer->GetDevice());
        m_Offscreen->Resize(1280, 720);

        // --- DirectX 11 Scene Renderer (HLSL SM 5.0) -------------------------
        m_SceneRenderer = std::make_unique<LAEEB::DX11SceneRenderer>(
            m_Renderer->GetDevice(),
            m_Renderer->GetDeviceContext()
        );
        m_SceneRenderer->RegisterMesh("cube",     LAEEB::PrimitiveMesh::CreateCube());
        m_SceneRenderer->RegisterMesh("sphere",   LAEEB::PrimitiveMesh::CreateSphere());
        m_SceneRenderer->RegisterMesh("cylinder", LAEEB::PrimitiveMesh::CreateCylinder());
        m_SceneRenderer->RegisterMesh("cone",     LAEEB::PrimitiveMesh::CreateCone());
        m_SceneRenderer->RegisterMesh("torus",    LAEEB::PrimitiveMesh::CreateTorus());
        m_SceneRenderer->RegisterMesh("capsule",  LAEEB::PrimitiveMesh::CreateCapsule());
        m_SceneRenderer->RegisterMesh("grid",     LAEEB::PrimitiveMesh::CreateGrid(12.0f, 24));

        // --- GPU 3D Pyro Fluid Compute + Volumetric Raymarcher ---------------
        m_PyroRenderer = std::make_unique<LAEEB::DX11PyroRenderer>(
            m_Renderer->GetDevice(),
            m_Renderer->GetDeviceContext(),
            64
        );

        // --- GPU 3D Glowing Fire Embers & Sparks -----------------------------
        m_ParticleRenderer = std::make_unique<LAEEB::DX11ParticleRenderer>(
            m_Renderer->GetDevice(),
            m_Renderer->GetDeviceContext(),
            512
        );

        // --- Orbit Camera (DirectX 11 NDC, no Y flip) ------------------------
        m_Camera = std::make_unique<LAEEB::OrbitCamera>();
        m_Camera->SetFlipY(false);
        m_Camera->SetDistance(7.0f);
        m_Camera->SetTarget({ 0.0f, 0.5f, 0.0f });

        // --- ECS Scene Setup -------------------------------------------------
        m_Scene = LAEEB::Scene::Create("DefaultScene");
        CreateDefaultScene();

        // --- Editor Panels ---------------------------------------------------
        m_HierarchyPanel = std::make_unique<LAEEB::Editor::HierarchyPanel>(m_Scene);
        m_HierarchyPanel->SetOnImportObj([this](const std::string& path, std::string& outKey) -> bool {
            LAEEB::MeshData mesh;
            std::string err;
            if (!LAEEB::ObjLoader::Load(path, mesh, &err)) {
                LAEEB_LOG_WARN(err);
                return false;
            }
            outKey = std::filesystem::path(path).stem().string();
            if (m_SceneRenderer) m_SceneRenderer->RegisterMesh(outKey, mesh);
            return true;
        });
        m_InspectorPanel = std::make_unique<LAEEB::Editor::InspectorPanel>(m_Scene);
        m_ViewportPanel  = std::make_unique<LAEEB::Editor::ViewportPanel>(
            m_Offscreen.get(), m_SceneRenderer.get(), m_Camera.get()
        );
        m_ViewportPanel->SetActiveScene(m_Scene);
        m_ViewportPanel->SetPyroRenderer(m_PyroRenderer.get());
        m_ViewportPanel->SetParticleRenderer(m_ParticleRenderer.get());
        m_ViewportPanel->SetGpuName(m_Renderer->GetAdapterName());
        m_ViewportPanel->SetOnEntitySelected([this](LAEEB::EntityID id) {
            if (m_HierarchyPanel) m_HierarchyPanel->SetSelected(id);
        });
        m_ViewportPanel->SetSimulationState(&m_IsPlaying, [this]() {
            if (m_PhysicsWorld) m_PhysicsWorld->Reset();
            OnNewScene();
        });

        // --- Jolt Physics Multi-Core Rigid-Body World ------------------------
        m_PhysicsWorld = std::make_unique<LAEEB::JoltPhysicsWorld>();

        // --- Backend-Agnostic Render Graph -----------------------------------
        m_RenderGraph = std::make_unique<LAEEB::RenderGraph>();
        m_RenderGraph->ClearPasses();
        LAEEB::RenderGraphPass geometry;
        geometry.Name        = "Opaque Geometry Pass (DX11)";
        geometry.Description = "Renders the editor floor grid and ECS scene meshes via DirectX 11 HLSL SM 5.0.";
        geometry.ShaderName  = "assets/shaders/scene/scene_mesh.hlsl (VSMain / PSMain)";
        geometry.Outputs     = { "Viewport Color (RGBA8_UNORM)", "Viewport Depth (D32_FLOAT)" };
        geometry.ExecuteFn   = [this]() {
            if (m_ViewportPanel && m_Renderer) {
                m_ViewportPanel->OnRender(m_Renderer->GetDeviceContext(), m_ElapsedTime);
            }
        };
        m_RenderGraph->AddPass(std::move(geometry));

        LAEEB::RenderGraphPass pyroPass;
        pyroPass.Name        = "Volumetric Pyro Pass (DX11 Compute + Raymarch)";
        pyroPass.Type        = LAEEB::PassType::Compute;
        pyroPass.Description = "GPU 3D Navier-Stokes fluid solver (Vorticity + Jacobi Pressure + Occupancy) and volumetric raymarching.";
        pyroPass.ShaderName  = "pyro_sim.hlsl + pyro_raymarch.hlsl";
        pyroPass.Inputs      = { "Viewport Depth (D32_FLOAT)", "3D Density/Temp/Fuel Grid", "16^3 Occupancy Grid" };
        pyroPass.Outputs     = { "Viewport Color (Volumetric Alpha Blend)" };
        pyroPass.ExecuteFn   = [this]() {
            if (m_ViewportPanel) {
                float hg    = m_PyroLabPanel ? m_PyroLabPanel->GetHGAnisotropy() : 0.45f;
                int   ov    = m_PyroLabPanel ? m_PyroLabPanel->GetVolumeStyleOverride() : -1;
                int   style = m_StyleManager ? static_cast<int>(m_StyleManager->GetActiveProfile().Preset) : 0;
                m_ViewportPanel->OnRenderPyro(hg, ov, style);
            }
        };
        m_RenderGraph->AddPass(std::move(pyroPass));

        LAEEB::RenderGraphPass particlePass;
        particlePass.Name        = "GPU Particle Pass (DX11 Embers & Sparks)";
        particlePass.Type        = LAEEB::PassType::Raster;
        particlePass.Description = "Instanced 3D camera-facing additive ember billboards swirled by Pyro turbulence & wind.";
        particlePass.ShaderName  = "assets/shaders/particles/particles_dx11.hlsl";
        particlePass.Inputs      = { "Viewport Depth (D32_FLOAT)", "Particle StructuredBuffer (512)" };
        particlePass.Outputs     = { "Viewport Color (Additive Glow)" };
        particlePass.ExecuteFn   = [this]() {
            if (m_ViewportPanel) m_ViewportPanel->OnRenderParticles();
        };
        m_RenderGraph->AddPass(std::move(particlePass));

        m_ConsolePanel     = std::make_unique<LAEEB::Editor::ConsolePanel>();
        m_PerformancePanel = std::make_unique<LAEEB::Editor::PerformancePanel>();
        m_RenderGraphPanel = std::make_unique<LAEEB::Editor::RenderGraphPanel>(m_RenderGraph.get());
        m_EditorLayout     = std::make_unique<LAEEB::Editor::EditorLayout>(m_Config);

        // --- Shader Compiler & HLSL Workbench --------------------------------
        LAEEB::ShaderCompiler::Init();
        m_ShaderEditorPanel = std::make_unique<LAEEB::Editor::ShaderEditorPanel>();
        m_ShaderEditorPanel->SetOnHLSLCompiled([this](const std::vector<uint8_t>& vs,
                                                      const std::vector<uint8_t>& ps,
                                                      const LAEEB::ShaderReflectionData&) {
            if (m_SceneRenderer) {
                m_SceneRenderer->RecreatePipelineFromBytecode(vs, ps);
            }
        });
        m_ShaderEditorPanel->SetOnParameterChanged([this](float densityScale, float lightIntensity, float roughness) {
            if (m_SceneRenderer) {
                m_SceneRenderer->SetArtisticParameters(densityScale, lightIntensity, roughness);
            }
        });
        m_ShaderEditorPanel->CompileCurrentShader();

        // --- Style Profile Manager -------------------------------------------
        m_StyleManager      = std::make_unique<LAEEB::StyleProfileManager>();
        m_StyleProfilePanel = std::make_unique<LAEEB::Editor::StyleProfilePanel>(m_StyleManager.get());
        m_StyleProfilePanel->SetOnStyleChanged([this](const LAEEB::StyleProfile& style) {
            if (m_SceneRenderer) {
                m_SceneRenderer->SetArtisticParameters(style.DensityScale, style.LightIntensity, style.Roughness);
                m_SceneRenderer->SetStyleMode(static_cast<int>(style.Preset), style.OutlineWidth);
            }
        });

        // --- Pyro Volumetric Lab ---------------------------------------------
        m_PyroSolver = std::make_unique<engine::simulation::PyroSolver>(engine::simulation::GridResolution{ 64, 64, 64 });
        m_PyroSolver->inject({ 0.5f, 0.15625f, 0.5f }, 0.09375f, 2.5f, 400.0f, 1.0f, { 0.0f, 1.0f, 0.0f });
        m_PyroLabPanel = std::make_unique<LAEEB::Editor::PyroLabPanel>(m_PyroSolver.get(), m_PyroRenderer.get());

        // --- Shared Neural Motion Lab (Milestones 1 & 2) ---------------------
        m_NeuralMotionPanel = std::make_unique<LAEEB::Editor::NeuralMotionPanel>();
        m_ViewportPanel->SetHumanoid(&m_NeuralMotionPanel->GetCharacter(), true);

        // --- Built-in Playable Mini-Game (Pyro Arena) ------------------------
        m_PyroArenaGame = std::make_unique<LAEEB::PyroArenaGame>();
        m_ViewportPanel->SetGame(m_PyroArenaGame.get());

        // --- MAgArRO Multi-AI Scene Renderer Panel ---------------------------
        m_MAgArROPanel = std::make_unique<LAEEB::Editor::MAgArROPanel>(m_Scene, m_Camera.get());
        m_MAgArROPanel->SetHumanoid(&m_NeuralMotionPanel->GetCharacter());
        m_MAgArROPanel->SetPyroRenderer(m_PyroRenderer.get());

        // --- Learning Mode ---------------------------------------------------
        m_LearningModule = std::make_unique<LAEEB::LearningModule>();
        m_LearningPanel  = std::make_unique<LAEEB::Editor::LearningPanel>(m_LearningModule.get());
        m_LearningPanel->SetOnApplyLesson([this](size_t lessonIndex) {
            if (lessonIndex == 0 && m_PyroSolver) {
                m_PyroSolver->reset();
                m_PyroSolver->inject({ 0.5f, 0.125f, 0.5f }, 0.09375f, 3.0f, 450.0f, 1.0f, { 0.0f, 1.0f, 0.0f });
            } else if (lessonIndex == 1 && m_StyleManager) {
                m_StyleManager->ApplyPreset(LAEEB::StylePreset::Cel);
                if (m_SceneRenderer) {
                    const auto& p = m_StyleManager->GetActiveProfile();
                    m_SceneRenderer->SetArtisticParameters(p.DensityScale, p.LightIntensity, p.Roughness);
                    m_SceneRenderer->SetStyleMode(static_cast<int>(p.Preset), p.OutlineWidth);
                }
            } else if (lessonIndex == 2 && m_PyroSolver) {
                m_PyroSolver->reset();
                m_PyroSolver->inject({ 0.3125f, 0.234375f, 0.5f }, 0.0625f, 2.0f, 300.0f, 0.8f, { 0.0f, 0.5f, 0.0f });
                m_PyroSolver->inject({ 0.6875f, 0.234375f, 0.5f }, 0.0625f, 2.0f, 300.0f, 0.8f, { 0.0f, 0.5f, 0.0f });
            } else if (lessonIndex == 3 && m_StyleManager) {
                m_StyleManager->ApplyPreset(LAEEB::StylePreset::Realistic);
                if (m_SceneRenderer) {
                    m_SceneRenderer->SetArtisticParameters(2.5f, 2.0f, 0.5f);
                    m_SceneRenderer->SetStyleMode(0, 0.0f);
                }
            }
        });

        // --- Multi-Role AI Assistant -----------------------------------------
        m_AIAssistant      = std::make_unique<LAEEB::AIAssistant>();
        m_AIAssistantPanel = std::make_unique<LAEEB::Editor::AIAssistantPanel>(m_AIAssistant.get());
        m_AIAssistant->SetOnApplyMutation([this](const LAEEB::ParameterMutation& mutation, bool isUndo) {
            if (mutation.TargetSystem == "StyleProfile" && m_StyleManager) {
                if (mutation.ParameterName == "PresetName") {
                    if (mutation.NewString == "Cel")        m_StyleManager->ApplyPreset(LAEEB::StylePreset::Cel);
                    else if (mutation.NewString == "Pixel") m_StyleManager->ApplyPreset(LAEEB::StylePreset::Pixel);
                    else if (mutation.NewString == "Ink")   m_StyleManager->ApplyPreset(LAEEB::StylePreset::Ink);
                    else                                    m_StyleManager->ApplyPreset(LAEEB::StylePreset::Realistic);
                } else if (mutation.ParameterName == "OutlineWidth") {
                    m_StyleManager->GetActiveProfile().OutlineWidth = isUndo ? mutation.OldValue : mutation.NewValue;
                } else if (mutation.ParameterName == "DensityScale") {
                    m_StyleManager->GetActiveProfile().DensityScale = isUndo ? mutation.OldValue : mutation.NewValue;
                }
                if (m_SceneRenderer) {
                    const auto& p = m_StyleManager->GetActiveProfile();
                    m_SceneRenderer->SetArtisticParameters(p.DensityScale, p.LightIntensity, p.Roughness);
                    m_SceneRenderer->SetStyleMode(static_cast<int>(p.Preset), p.OutlineWidth);
                }
            } else if (mutation.TargetSystem == "PyroSolver" && m_PyroSolver) {
                if (mutation.ParameterName == "Buoyancy") {
                    m_PyroSolver->inject({ 0.5f, 0.1875f, 0.5f }, 0.09375f, 2.5f, 400.0f, 1.0f, { 0.0f, 1.0f, 0.0f });
                }
            }
        });

        // --- Input & Window Events -------------------------------------------
        LAEEB::EventBus::Subscribe<LAEEB::MouseButtonEvent>([this](const LAEEB::MouseButtonEvent& e) {
            if (m_ViewportPanel && (!e.IsPressed() || m_ViewportPanel->IsHovered())) {
                m_Camera->OnMouseButton(e.GetButton(), e.IsPressed());
            }
        });
        LAEEB::EventBus::Subscribe<LAEEB::MouseMovedEvent>([this](const LAEEB::MouseMovedEvent& e) {
            m_Camera->OnMouseMove(e.GetX(), e.GetY());
        });
        LAEEB::EventBus::Subscribe<LAEEB::MouseScrollEvent>([this](const LAEEB::MouseScrollEvent& e) {
            if (m_ViewportPanel && m_ViewportPanel->IsHovered()) {
                m_Camera->OnMouseScroll(e.GetYOffset());
            }
        });
        LAEEB::EventBus::Subscribe<LAEEB::WindowResizeEvent>([this](const LAEEB::WindowResizeEvent& e) {
            if (e.GetWidth() == 0 || e.GetHeight() == 0) return;
            m_Width  = e.GetWidth();
            m_Height = e.GetHeight();
            if (m_Renderer) m_Renderer->Resize(m_Width, m_Height);
        });

        LAEEB_LOG_INFO("LAEEB DirectX 11 + HLSL Workbench initialized successfully.");
    }

    void OnFixedUpdate(float fixedDeltaTime) override {
        if (m_IsPlaying && m_Scene) {
            if (m_PhysicsWorld && m_PhysicsWorld->IsInitialized()) {
                m_PhysicsWorld->Step(fixedDeltaTime, *m_Scene);
            } else {
                m_Scene->OnUpdate(fixedDeltaTime);
            }
        }
        if (m_PyroArenaGame && m_NeuralMotionPanel) {
            m_PyroArenaGame->OnFixedUpdate(fixedDeltaTime, &m_NeuralMotionPanel->GetCharacter(), m_PyroRenderer.get());
        }
        if (m_NeuralMotionPanel) {
            // Milestone 7: Feed live Jolt Physics terrain height raycast into the humanoid!
            if (m_PhysicsWorld && m_PhysicsWorld->IsInitialized()) {
                auto& ch = m_NeuralMotionPanel->GetCharacter();
                glm::vec3 rp = ch.GetRootPosition();
                ch.SetGroundHeight(m_PhysicsWorld->RaycastGroundHeight(rp.x, rp.z));
            }
            // When Pyro Arena is active, the game drives WASD target poses while PD physics still runs
            if (m_PyroArenaGame && m_PyroArenaGame->IsActive()) {
                m_NeuralMotionPanel->GetCharacter().Step(fixedDeltaTime, LAEEB::MotionControlMode::PDPhysicsTracking);
            } else {
                m_NeuralMotionPanel->OnFixedUpdate(fixedDeltaTime);
            }
            if (m_ViewportPanel) {
                m_ViewportPanel->SetHumanoid(&m_NeuralMotionPanel->GetCharacter(), m_NeuralMotionPanel->IsVisible());
            }
        }
    }

    void OnUpdate(float deltaTime) override {
        m_ElapsedTime += deltaTime;

        // Drive GPU Pyro emitter directly from ECS PyroVolumeComponent when enabled
        if (m_PyroRenderer && m_PyroRenderer->IsReady() && m_Scene && m_PyroLabPanel && m_PyroLabPanel->IsUsingSceneEmitter()) {
            auto& reg = m_Scene->GetRegistry();
            if (auto* pyroPool = reg.GetPool<LAEEB::PyroVolumeComponent>()) {
                for (auto& [id, pvc] : *pyroPool) {
                    m_PyroRenderer->GetSimSettings().Wind = pvc.Wind;

                    bool shouldInject = (m_PyroLabPanel->IsPlaying() && pvc.ContinuousEmit) || pvc.TriggerBurst;
                    if (shouldInject) {
                        glm::vec3 dir = pvc.EmitDirection;
                        if (reg.Has<LAEEB::TransformComponent>(id)) {
                            const auto& rotDeg = reg.Get<LAEEB::TransformComponent>(id).Rotation;
                            glm::mat4 rotMat = glm::mat4_cast(glm::quat(glm::radians(rotDeg)));
                            dir = glm::vec3(rotMat * glm::vec4(dir, 0.0f));
                        }
                        if (glm::length(dir) > 1e-4f) dir = glm::normalize(dir);
                        else dir = { 0.0f, 1.0f, 0.0f };

                        m_PyroRenderer->Inject(
                            pvc.EmitterLocalPos,
                            pvc.EmitterRadius,
                            pvc.EmitDensity,
                            pvc.EmitTemperature,
                            pvc.EmitFuel,
                            dir * pvc.JetSpeed,
                            pvc.Turbulence
                        );
                        pvc.TriggerBurst = false;
                    }
                    break;
                }
            }
        }

        if (m_ParticleRenderer && m_ParticleRenderer->IsReady()) {
            glm::vec3 wind = m_PyroRenderer ? m_PyroRenderer->GetSimSettings().Wind : glm::vec3(0.0f);
            m_ParticleRenderer->Update(deltaTime, wind);
        }
        if (m_PyroLabPanel) m_PyroLabPanel->OnUpdate(deltaTime);
        if (m_MAgArROPanel) m_MAgArROPanel->OnUpdate(deltaTime);
    }

    void OnRender() override {
        if (!m_Renderer) return;

        // 1. Execute offscreen 3D Render Graph passes
        if (m_RenderGraph) {
            m_RenderGraph->Execute();
        }

        // 2. Bind swapchain backbuffer and draw ImGui Editor UI
        m_Renderer->BeginFrame(0.06f, 0.07f, 0.09f, 1.0f);
        LAEEB::ImGuiLayer::Begin();

        // Global Editor Shortcuts (Ctrl+N, Ctrl+O, Ctrl+S)
        if (ImGui::GetIO().KeyCtrl) {
            if (ImGui::IsKeyPressed(ImGuiKey_N)) OnNewScene();
            if (ImGui::IsKeyPressed(ImGuiKey_O)) OnOpenScene();
            if (ImGui::IsKeyPressed(ImGuiKey_S)) OnSaveScene();
        }

        m_EditorLayout->BeginDockSpace();
        m_EditorLayout->DrawMenuBar(
            [this]() { OnNewScene(); },
            [this]() { OnOpenScene(); },
            [this]() { OnSaveScene(); },
            [this]() { OnSaveSceneAs(); },
            [this]() { Close(); }
        );

        if (m_Config.ShowViewport && m_ViewportPanel) {
            if (m_HierarchyPanel) m_ViewportPanel->SetSelectedEntity(m_HierarchyPanel->GetSelected());
            m_ViewportPanel->DrawUI();
        }
        if (m_Config.ShowHierarchy && m_HierarchyPanel)             m_HierarchyPanel->Draw();
        if (m_Config.ShowInspector && m_InspectorPanel && m_HierarchyPanel)
            m_InspectorPanel->Draw(m_HierarchyPanel->GetSelected());
        if (m_Config.ShowConsole && m_ConsolePanel)                 m_ConsolePanel->Draw();
        if (m_Config.ShowPerformance && m_PerformancePanel && m_ViewportPanel)
            m_PerformancePanel->Draw(m_Camera.get(), m_ViewportPanel->GetWidth(), m_ViewportPanel->GetHeight());
        if (m_Config.ShowRenderGraph && m_RenderGraphPanel)         m_RenderGraphPanel->Draw();
        if (m_Config.ShowShaderWorkbench && m_ShaderEditorPanel)    m_ShaderEditorPanel->Draw();
        if (m_Config.ShowStyleProfiles && m_StyleProfilePanel)      m_StyleProfilePanel->Draw();
        if (m_Config.ShowPyroLab && m_PyroLabPanel)                 m_PyroLabPanel->Draw();
        if (m_NeuralMotionPanel)                                    m_NeuralMotionPanel->Draw();
        if (m_MAgArROPanel)                                         m_MAgArROPanel->Draw();
        if (m_Config.ShowLearningMode && m_LearningPanel)           m_LearningPanel->Draw();
        if (m_Config.ShowAIAssistant && m_AIAssistantPanel)         m_AIAssistantPanel->Draw();

        m_EditorLayout->EndDockSpace();

        LAEEB::ImGuiLayer::EndDX11();
        m_Renderer->EndFrame(true);
    }

    void OnShutdown() override {
        LAEEB_LOG_INFO("Shutting down LAEEB Engine.");
        m_Config.Save("laeeb_config.json");

        m_AIAssistantPanel.reset();
        m_AIAssistant.reset();
        m_LearningPanel.reset();
        m_LearningModule.reset();
        m_PyroLabPanel.reset();
        m_MAgArROPanel.reset();
        m_PyroArenaGame.reset();
        m_PhysicsWorld.reset();
        m_NeuralMotionPanel.reset();
        m_PyroSolver.reset();
        m_StyleProfilePanel.reset();
        m_StyleManager.reset();
        m_ShaderEditorPanel.reset();
        LAEEB::ShaderCompiler::Shutdown();
        LAEEB::SoundEngine::Shutdown();
        m_ViewportPanel.reset();
        m_HierarchyPanel.reset();
        m_InspectorPanel.reset();
        m_ConsolePanel.reset();
        m_PerformancePanel.reset();
        m_RenderGraphPanel.reset();
        m_EditorLayout.reset();
        m_ParticleRenderer.reset();
        m_PyroRenderer.reset();
        m_SceneRenderer.reset();
        m_Offscreen.reset();
        LAEEB::ImGuiLayer::Shutdown();
        m_Renderer.reset();
    }

private:
    void CreateDefaultScene() {
        m_Scene->Clear();

        auto camera = m_Scene->CreateEntity("MainCamera");
        auto& cam   = camera.AddComponent<LAEEB::CameraComponent>();
        cam.FOV     = 60.0f;
        camera.GetComponent<LAEEB::TransformComponent>().Translation = { 0.0f, 1.5f, 5.0f };

        auto sun      = m_Scene->CreateEntity("SunLight");
        auto& light   = sun.AddComponent<LAEEB::LightComponent>();
        light.Color   = { 1.0f, 0.95f, 0.8f };
        light.Intensity = 2.2f;

        auto cube = m_Scene->CreateEntity("Cube");
        cube.AddComponent<LAEEB::MeshRendererComponent>("cube");
        cube.AddComponent<LAEEB::MaterialComponent>(glm::vec4(0.90f, 0.48f, 0.22f, 1.0f), 0.35f, 0.45f);
        cube.GetComponent<LAEEB::TransformComponent>().Translation = { -2.2f, 0.5f, 0.0f };

        auto sphere = m_Scene->CreateEntity("Sphere");
        sphere.AddComponent<LAEEB::MeshRendererComponent>("sphere");
        sphere.AddComponent<LAEEB::MaterialComponent>(glm::vec4(0.28f, 0.62f, 0.94f, 1.0f), 0.22f, 0.72f);
        sphere.GetComponent<LAEEB::TransformComponent>().Translation = { 2.2f, 0.5f, 0.0f };

        auto cloud = m_Scene->CreateEntity("PyroCloudVolume");
        auto& pvc  = cloud.AddComponent<LAEEB::PyroVolumeComponent>();
        pvc.BoxMin = { -1.8f, 0.0f, -1.8f };
        pvc.BoxMax = {  1.8f, 3.6f,  1.8f };
        pvc.DensityScale     = 1.6f;
        pvc.TemperatureScale = 1.2f;
        cloud.GetComponent<LAEEB::TransformComponent>().Translation = { 0.0f, 0.0f, 0.0f };
    }

    void OnNewScene() {
        CreateDefaultScene();
        if (m_HierarchyPanel) m_HierarchyPanel->SetScene(m_Scene);
        if (m_InspectorPanel) m_InspectorPanel->SetScene(m_Scene);
        if (m_ViewportPanel)  m_ViewportPanel->SetActiveScene(m_Scene);
        LAEEB_LOG_INFO("Created new default scene.");
    }

    void OnSaveScene() {
        std::filesystem::create_directories("assets/scenes");
        std::string path = m_Config.LastOpenedScene;
        if (path.empty()) path = "assets/scenes/default.scene";
        LAEEB::SceneSerializer serializer(m_Scene);
        serializer.Serialize(path);
    }

    void OnSaveSceneAs() { OnSaveScene(); }

    void OnOpenScene() {
        std::string path = m_Config.LastOpenedScene;
        if (path.empty()) path = "assets/scenes/default.scene";
        LAEEB::SceneSerializer serializer(m_Scene);
        if (serializer.Deserialize(path)) {
            if (m_HierarchyPanel) m_HierarchyPanel->SetScene(m_Scene);
            if (m_InspectorPanel) m_InspectorPanel->SetScene(m_Scene);
            if (m_ViewportPanel)  m_ViewportPanel->SetActiveScene(m_Scene);
        }
    }

    std::unique_ptr<LAEEB::DX11Renderer>          m_Renderer;
    std::unique_ptr<LAEEB::DX11OffscreenViewport> m_Offscreen;
    std::unique_ptr<LAEEB::DX11SceneRenderer>     m_SceneRenderer;
    std::unique_ptr<LAEEB::DX11PyroRenderer>      m_PyroRenderer;
    std::unique_ptr<LAEEB::DX11ParticleRenderer>  m_ParticleRenderer;
    std::unique_ptr<LAEEB::OrbitCamera>           m_Camera;
    std::unique_ptr<LAEEB::RenderGraph>           m_RenderGraph;
    std::shared_ptr<LAEEB::Scene>                 m_Scene;

    LAEEB::ProjectConfig                             m_Config;
    std::unique_ptr<LAEEB::Editor::HierarchyPanel>   m_HierarchyPanel;
    std::unique_ptr<LAEEB::Editor::InspectorPanel>   m_InspectorPanel;
    std::unique_ptr<LAEEB::Editor::ViewportPanel>    m_ViewportPanel;
    std::unique_ptr<LAEEB::Editor::ConsolePanel>     m_ConsolePanel;
    std::unique_ptr<LAEEB::Editor::PerformancePanel> m_PerformancePanel;
    std::unique_ptr<LAEEB::Editor::RenderGraphPanel> m_RenderGraphPanel;
    std::unique_ptr<LAEEB::Editor::ShaderEditorPanel> m_ShaderEditorPanel;
    std::unique_ptr<LAEEB::Editor::StyleProfilePanel> m_StyleProfilePanel;
    std::unique_ptr<LAEEB::Editor::PyroLabPanel>      m_PyroLabPanel;
    std::unique_ptr<LAEEB::Editor::NeuralMotionPanel> m_NeuralMotionPanel;
    std::unique_ptr<LAEEB::Editor::MAgArROPanel>      m_MAgArROPanel;
    std::unique_ptr<LAEEB::PyroArenaGame>             m_PyroArenaGame;
    std::unique_ptr<LAEEB::JoltPhysicsWorld>          m_PhysicsWorld;
    std::unique_ptr<LAEEB::Editor::LearningPanel>     m_LearningPanel;
    std::unique_ptr<LAEEB::Editor::AIAssistantPanel> m_AIAssistantPanel;
    std::unique_ptr<LAEEB::Editor::EditorLayout>     m_EditorLayout;

    std::unique_ptr<LAEEB::StyleProfileManager>      m_StyleManager;
    std::unique_ptr<engine::simulation::PyroSolver>  m_PyroSolver;
    std::unique_ptr<LAEEB::LearningModule>           m_LearningModule;
    std::unique_ptr<LAEEB::AIAssistant>              m_AIAssistant;

    uint32_t m_Width       = 1280;
    uint32_t m_Height      = 720;
    float    m_ElapsedTime = 0.0f;
    bool     m_IsPlaying   = false;
};

int main(int /*argc*/, char** /*argv*/) {
    try {
        if (!std::filesystem::exists("assets") && std::filesystem::exists(ENGINE_SOURCE_DIR)) {
            std::filesystem::current_path(ENGINE_SOURCE_DIR);
        }
        SandboxApp app;
        app.Run();
    } catch (const std::exception& e) {
        LAEEB_LOG_FATAL("Fatal error: ", e.what());
        std::cerr << "[LAEEB] Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        LAEEB_LOG_FATAL("Unknown fatal error occurred!");
        std::cerr << "[LAEEB] Unknown fatal error occurred!" << std::endl;
        return 1;
    }
    return 0;
}
