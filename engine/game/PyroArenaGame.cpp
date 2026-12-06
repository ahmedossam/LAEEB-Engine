#include "PyroArenaGame.h"
#include "engine/platform/Input.h"
#include "engine/audio/SoundEngine.h"
#include "engine/core/Log.h"

#include <imgui.h>
#include <gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace LAEEB {

    PyroArenaGame::PyroArenaGame() {
        m_WalkClip = MotionClip::CreateWalkClip();
        m_JogClip  = MotionClip::CreateJogClip();
        m_IdleClip = MotionClip::CreateIdleClip();
        SpawnOrbs();
    }

    void PyroArenaGame::SpawnOrbs() {
        m_Orbs.clear();
        const int count = 6;
        const float radius = 4.2f;
        for (int i = 0; i < count; ++i) {
            float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f + 0.35f;
            CollectibleOrb orb;
            orb.Position = { std::cos(angle) * radius, 0.85f, std::sin(angle) * radius };
            orb.Phase    = static_cast<float>(i) * 1.1f;
            orb.Collected = false;
            m_Orbs.push_back(orb);
        }
    }

    void PyroArenaGame::SetMultiHumanoidDemo(bool enabled) {
        m_MultiHumanoidDemo = enabled;
        m_Companions.clear();
        if (enabled) {
            HumanoidCharacter tall;
            tall.ApplyProportions({ 1.24f, 1.15f, 1.12f, 1.05f, 86.0f });
            tall.ResetStanding({ -2.4f, 0.0f, 3.2f });

            HumanoidCharacter compact;
            compact.ApplyProportions({ 0.84f, 0.88f, 0.92f, 1.10f, 96.0f });
            compact.ResetStanding({ 2.4f, 0.0f, 3.2f });

            m_Companions.push_back(std::move(tall));
            m_Companions.push_back(std::move(compact));
            LAEEB_LOG_INFO("Shared Neural Motion (Milestone 5): Spawned Tall Athlete + Compact Heavy companions.");
        }
    }

    void PyroArenaGame::StartGame(HumanoidCharacter* player) {
        m_Active   = true;
        m_GameOver = false;
        Restart(player);
        SoundEngine::PlayGameStart();
        LAEEB_LOG_INFO("Pyro Arena Mini-Game started! Use W/A/S/D + Shift to collect gold orbs and dodge the fire.");
    }

    void PyroArenaGame::StopGame() {
        m_Active   = false;
        m_GameOver = false;
    }

    void PyroArenaGame::Restart(HumanoidCharacter* player) {
        m_GameOver       = false;
        m_Score          = 0;
        m_OrbsCollected  = 0;
        m_Health         = 100.0f;
        m_Elapsed        = 0.0f;
        m_DamageCooldown = 0.0f;
        m_AnimTime       = 0.0f;
        m_FlameAngle     = 0.0f;
        SpawnOrbs();
        if (player) {
            player->GetPDStiffness() = 160.0f;
            player->ResetStanding({ 0.0f, 0.0f, 3.8f });
        }
    }

    void PyroArenaGame::OnFixedUpdate(float fixedDt, HumanoidCharacter* player, DX11PyroRenderer* gpuPyro) {
        // Update shared companions even outside game if toggled on
        if (m_MultiHumanoidDemo) {
            m_AnimTime += fixedDt;
            for (auto& comp : m_Companions) {
                m_WalkClip.ApplyTargetPose(m_AnimTime, comp, false);
                comp.Step(fixedDt, MotionControlMode::PDPhysicsTracking);
            }
        }

        if (!m_Active || m_GameOver || !player) return;

        m_Elapsed += fixedDt;
        if (m_DamageCooldown > 0.0f) m_DamageCooldown -= fixedDt;

        // WASD / Arrow keyboard steering (Windows VK codes: 'W'=0x57, 'S'=0x53, 'A'=0x41, 'D'=0x44, Shift=0x10)
        glm::vec3 moveDir{ 0.0f };
        if (Input::IsKeyPressed('W') || Input::IsKeyPressed(0x26)) moveDir.z -= 1.0f;
        if (Input::IsKeyPressed('S') || Input::IsKeyPressed(0x28)) moveDir.z += 1.0f;
        if (Input::IsKeyPressed('A') || Input::IsKeyPressed(0x25)) moveDir.x -= 1.0f;
        if (Input::IsKeyPressed('D') || Input::IsKeyPressed(0x27)) moveDir.x += 1.0f;

        bool sprinting = Input::IsKeyPressed(0x10);
        float speed = sprinting ? 4.4f : 2.5f;

        if (glm::length(moveDir) > 0.01f) {
            moveDir = glm::normalize(moveDir);
            glm::vec3 pos = player->GetRootPosition();
            pos.x = std::clamp(pos.x + moveDir.x * speed * fixedDt, -9.5f, 9.5f);
            pos.z = std::clamp(pos.z + moveDir.z * speed * fixedDt, -9.5f, 9.5f);
            player->SetRootPosition(pos);

            // Smoothly face movement direction
            float targetYaw = std::atan2(moveDir.x, moveDir.z);
            glm::vec3 rot = player->GetRootRotation();
            rot.y = targetYaw;
            player->SetRootRotation(rot);

            m_AnimTime += fixedDt * (sprinting ? 1.35f : 1.0f);
            if (sprinting) m_JogClip.ApplyTargetPose(m_AnimTime, *player, false);
            else           m_WalkClip.ApplyTargetPose(m_AnimTime, *player, false);
        } else {
            m_AnimTime += fixedDt;
            m_IdleClip.ApplyTargetPose(m_AnimTime, *player, false);
        }

        // Sweep central 3D GPU Pyro flamethrower smoothly around the arena!
        m_FlameAngle += fixedDt * 0.75f;
        glm::vec3 flameDir{ std::cos(m_FlameAngle), 0.14f, std::sin(m_FlameAngle) };
        if (gpuPyro && gpuPyro->IsReady()) {
            gpuPyro->Inject({ 0.5f, 0.25f, 0.5f }, 0.10f, 1.9f, 4.0f, 2.2f, flameDir * 4.5f, 0.35f);
        }

        // Check orb collection
        glm::vec3 pPos = player->GetRootPosition();
        bool allCollected = true;
        for (auto& orb : m_Orbs) {
            if (orb.Collected) continue;
            allCollected = false;
            float distXZ = glm::length(glm::vec2(pPos.x - orb.Position.x, pPos.z - orb.Position.z));
            if (distXZ < 0.95f) {
                orb.Collected = true;
                m_OrbsCollected++;
                m_Score += 100;
                m_HighScore = std::max(m_HighScore, m_Score);
                m_Health = std::min(100.0f, m_Health + 10.0f);
                SoundEngine::PlayOrbPickup();
                LAEEB_LOG_INFO("Pyro Arena: Collected Energy Orb! Score = ", m_Score);
            }
        }
        if (allCollected) {
            m_Score += 250; // Wave clear bonus!
            m_HighScore = std::max(m_HighScore, m_Score);
            SpawnOrbs();
        }

        // Check fire hazard collision (center fire column + sweeping flame jet)
        float distCenter = glm::length(glm::vec2(pPos.x, pPos.z));
        glm::vec2 toPlayer = (distCenter > 0.01f) ? glm::vec2(pPos.x, pPos.z) / distCenter : glm::vec2(1.0f, 0.0f);
        float jetAlign = glm::dot(toPlayer, glm::normalize(glm::vec2(flameDir.x, flameDir.z)));
        bool hitByFlame = (distCenter < 1.1f) || (distCenter < 2.6f && jetAlign > 0.86f);

        if (hitByFlame && m_DamageCooldown <= 0.0f) {
            m_Health -= 25.0f;
            m_DamageCooldown = 1.0f;
            player->ApplyPushImpulse({ toPlayer.x * 260.0f, 35.0f, toPlayer.y * 260.0f });
            if (m_Health <= 0.0f) {
                m_Health   = 0.0f;
                m_GameOver = true;
                player->GetPDStiffness() = 0.0f; // Ragdoll collapse on defeat!
                SoundEngine::PlayGameOver();
            } else {
                SoundEngine::PlayFireHit();
            }
        }
    }

    void PyroArenaGame::RenderShadows(DX11SceneRenderer* renderer) const {
        if (!renderer) return;
        if (m_Active) {
            for (const auto& orb : m_Orbs) {
                if (orb.Collected) continue;
                glm::mat4 m = glm::translate(glm::mat4(1.0f), orb.Position)
                            * glm::scale(glm::mat4(1.0f), glm::vec3(0.45f));
                renderer->DrawShadow("sphere", m);
            }
        }
        if (m_MultiHumanoidDemo) {
            for (const auto& comp : m_Companions) {
                const auto& joints = comp.GetJoints();
                for (size_t i = 0; i < kHumanoidJointCount; ++i) {
                    renderer->DrawShadow(i == (size_t)HumanoidJoint::Head ? "sphere" : "capsule", joints[i].WorldBoneMatrix);
                }
            }
        }
    }

    void PyroArenaGame::RenderObjects(DX11SceneRenderer* renderer, const glm::mat4& viewProj, float elapsedTime) const {
        if (!renderer) return;

        // Draw golden floating energy orbs when game is active
        if (m_Active) {
            for (const auto& orb : m_Orbs) {
                if (orb.Collected) continue;
                float bob = std::sin(elapsedTime * 3.5f + orb.Phase) * 0.16f;
                glm::mat4 orbM = glm::translate(glm::mat4(1.0f), orb.Position + glm::vec3(0.0f, bob, 0.0f))
                               * glm::rotate(glm::mat4(1.0f), elapsedTime * 2.2f + orb.Phase, glm::vec3(0.0f, 1.0f, 0.0f))
                               * glm::scale(glm::mat4(1.0f), glm::vec3(0.48f));
                renderer->Draw("sphere", orbM, { 1.0f, 0.82f, 0.18f, 1.0f }, viewProj, elapsedTime);

                glm::mat4 ringM = glm::translate(glm::mat4(1.0f), orb.Position + glm::vec3(0.0f, bob, 0.0f))
                                * glm::rotate(glm::mat4(1.0f), elapsedTime * 3.0f + orb.Phase, glm::vec3(1.0f, 0.5f, 0.0f))
                                * glm::scale(glm::mat4(1.0f), glm::vec3(0.85f));
                renderer->Draw("torus", ringM, { 0.30f, 0.92f, 1.0f, 1.0f }, viewProj, elapsedTime);
            }
        }

        // Draw Milestone 5 shared-controller companion humanoids
        if (m_MultiHumanoidDemo) {
            const glm::vec4 torsoCols[2] = { { 0.72f, 0.34f, 0.86f, 1.0f }, { 0.86f, 0.52f, 0.24f, 1.0f } };
            for (size_t c = 0; c < m_Companions.size(); ++c) {
                const auto& joints = m_Companions[c].GetJoints();
                for (size_t i = 0; i < kHumanoidJointCount; ++i) {
                    glm::vec4 col = { 0.78f, 0.82f, 0.88f, 1.0f };
                    std::string prim = "capsule";
                    if (i == (size_t)HumanoidJoint::Pelvis || i == (size_t)HumanoidJoint::Torso) col = torsoCols[c % 2];
                    else if (i == (size_t)HumanoidJoint::Head) { prim = "sphere"; col = { 0.90f, 0.78f, 0.66f, 1.0f }; }
                    renderer->Draw(prim, joints[i].WorldBoneMatrix, col, viewProj, elapsedTime);
                }
            }
        }
    }

    void PyroArenaGame::DrawHUD(float vx, float vy, float vw, float vh, HumanoidCharacter* player) {
        if (!m_Active) return;

        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Top-left Score & Health HUD card
        ImVec2 p0(vx + 14.0f, vy + 14.0f);
        ImVec2 p1(vx + 250.0f, vy + 102.0f);
        dl->AddRectFilled(p0, p1, IM_COL32(12, 15, 22, 210), 8.0f);
        dl->AddRect(p0, p1, IM_COL32(55, 175, 225, 180), 8.0f, 0, 1.5f);

        char scoreBuf[64];
        snprintf(scoreBuf, sizeof(scoreBuf), "PYRO ARENA   SCORE: %d", m_Score);
        dl->AddText(ImVec2(p0.x + 12.0f, p0.y + 10.0f), IM_COL32(255, 215, 80, 255), scoreBuf);

        char statsBuf[64];
        snprintf(statsBuf, sizeof(statsBuf), "Orbs: %d   Best: %d   Time: %.0fs", m_OrbsCollected, m_HighScore, m_Elapsed);
        dl->AddText(ImVec2(p0.x + 12.0f, p0.y + 32.0f), IM_COL32(190, 210, 230, 235), statsBuf);

        // Health bar
        ImVec2 hb0(p0.x + 12.0f, p0.y + 58.0f);
        ImVec2 hb1(p1.x - 12.0f, p0.y + 74.0f);
        dl->AddRectFilled(hb0, hb1, IM_COL32(45, 20, 24, 255), 4.0f);
        float hpFrac = std::clamp(m_Health / 100.0f, 0.0f, 1.0f);
        ImU32 hpCol = (hpFrac > 0.5f) ? IM_COL32(55, 210, 115, 255) : IM_COL32(240, 85, 65, 255);
        dl->AddRectFilled(hb0, ImVec2(hb0.x + (hb1.x - hb0.x) * hpFrac, hb1.y), hpCol, 4.0f);

        // Controls badge top-right
        const char* ctrl = "W/A/S/D: Move   SHIFT: Sprint   Dodge the Fire!";
        ImVec2 cSize = ImGui::CalcTextSize(ctrl);
        ImVec2 cp0(vx + vw - cSize.x - 28.0f, vy + 14.0f);
        ImVec2 cp1(vx + vw - 12.0f, vy + 42.0f);
        dl->AddRectFilled(cp0, cp1, IM_COL32(12, 15, 22, 200), 6.0f);
        dl->AddText(ImVec2(cp0.x + 8.0f, cp0.y + 6.0f), IM_COL32(160, 235, 255, 240), ctrl);

        // Game Over overlay
        if (m_GameOver) {
            ImVec2 g0(vx + vw * 0.5f - 140.0f, vy + vh * 0.5f - 60.0f);
            ImVec2 g1(vx + vw * 0.5f + 140.0f, vy + vh * 0.5f + 60.0f);
            dl->AddRectFilled(g0, g1, IM_COL32(18, 12, 16, 235), 10.0f);
            dl->AddRect(g0, g1, IM_COL32(245, 90, 75, 220), 10.0f, 0, 2.0f);
            dl->AddText(ImVec2(g0.x + 82.0f, g0.y + 18.0f), IM_COL32(255, 110, 95, 255), "GAME OVER!");
            char finalBuf[64];
            snprintf(finalBuf, sizeof(finalBuf), "Final Score: %d   (Best: %d)", m_Score, m_HighScore);
            dl->AddText(ImVec2(g0.x + 42.0f, g0.y + 44.0f), IM_COL32(240, 240, 245, 255), finalBuf);

            ImGui::SetCursorScreenPos(ImVec2(g0.x + 75.0f, g0.y + 76.0f));
            if (ImGui::Button("Play Again", ImVec2(130.0f, 28.0f))) {
                Restart(player);
            }
        }
    }

} // namespace LAEEB
