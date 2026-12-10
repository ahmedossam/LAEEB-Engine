#include "NeuralMotionPanel.h"
#include <imgui.h>
#include <algorithm>

namespace LAEEB::Editor {

NeuralMotionPanel::NeuralMotionPanel() {
    m_Clips.push_back(MotionClip::CreateIdleClip());
    m_Clips.push_back(MotionClip::CreateWalkClip());
    m_Clips.push_back(MotionClip::CreateJogClip());
    m_Clips.push_back(MotionClip::CreateCrouchClip());
    m_ActiveClipIdx = 1; // Default to Walk Forward
}

void NeuralMotionPanel::OnFixedUpdate(float fixedDt) {
    if (!m_ShowHumanoid) return;

    glm::vec3 desiredVel{ 0.0f };
    if (m_IsPlaying && m_ControlMode != MotionControlMode::ManualPoseRagdoll && !m_Clips.empty()) {
        m_PlaybackTime += fixedDt * m_PlaybackSpeed;
        const auto& clip = m_Clips[static_cast<size_t>(m_ActiveClipIdx)];
        if (m_UseNeuralPolicy && m_Policy.IsLoaded()) {
            float phase = std::fmod(m_PlaybackTime / std::max(clip.GetDuration(), 0.2f), 1.0f) * 6.2831853f;
            m_Policy.EvaluateAndApply(m_Character, phase);
        } else if (m_UseLatentSkill && m_Clips.size() >= 4) {
            float z = std::clamp(m_LatentSkillZ, 0.0f, 3.0f);
            size_t idxA = std::min<size_t>(static_cast<size_t>(std::floor(z)), 2);
            size_t idxB = idxA + 1;
            float blend = z - static_cast<float>(idxA);
            MotionClip::ApplyBlendedPose(m_Clips[idxA], m_Clips[idxB], blend, m_PlaybackTime, m_Character);
        } else {
            clip.ApplyTargetPose(m_PlaybackTime, m_Character, m_ControlMode == MotionControlMode::KinematicPlayback);
        }
        desiredVel = { 0.0f, 0.0f, clip.ForwardSpeed * m_PlaybackSpeed };
    }

    m_Character.Step(fixedDt, m_ControlMode);
    m_LastReward = m_Character.ComputeReward(desiredVel);
}

void NeuralMotionPanel::Draw() {
    ImGui::Begin("Neural Motion Lab");

    ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.96f, 1.0f), "SHARED NEURAL MOTION (MILESTONES 1 & 2)");
    ImGui::Checkbox("Show Humanoid in Viewport", &m_ShowHumanoid);
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset Standing")) {
        m_Character.ResetStanding({ 0.0f, 0.0f, 2.2f });
        m_PlaybackTime = 0.0f;
    }

    ImGui::Separator();

    // Control Mode & Reference Clip
    const char* modes[] = { "Kinematic Playback", "PD Physics Tracking", "Manual Pose / Ragdoll" };
    int modeIdx = static_cast<int>(m_ControlMode);
    if (ImGui::Combo("Control Mode", &modeIdx, modes, 3)) {
        m_ControlMode = static_cast<MotionControlMode>(modeIdx);
    }

    if (!m_Clips.empty()) {
        std::vector<const char*> clipNames;
        for (const auto& c : m_Clips) clipNames.push_back(c.Name.c_str());
        ImGui::Combo("Reference Clip", &m_ActiveClipIdx, clipNames.data(), static_cast<int>(clipNames.size()));
    }

    // Milestone 6: Continuous Latent Skill Space Blending
    ImGui::Checkbox("Latent Skill Blending (M6)", &m_UseLatentSkill);
    if (m_UseLatentSkill) {
        ImGui::SliderFloat("Skill Latent (z)", &m_LatentSkillZ, 0.0f, 3.0f, "%.2f");
        ImGui::TextDisabled("0.0=Idle | 1.0=Walk | 2.0=Jog | 3.0=Crouch");
    }

    if (m_IsPlaying) {
        if (ImGui::SmallButton("Pause Motion")) m_IsPlaying = false;
    } else {
        if (ImGui::SmallButton("Play Motion"))  m_IsPlaying = true;
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(130.0f);
    ImGui::SliderFloat("Speed", &m_PlaybackSpeed, 0.1f, 2.0f, "%.2fx");

    // PD Controller & Push Test (Milestone 1)
    if (ImGui::CollapsingHeader("PD Joint Controller & Physics Test", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Stiffness (Kp)", &m_Character.GetPDStiffness(), 0.0f, 300.0f, "%.1f");
        ImGui::SliderFloat("Damping (Kd)",   &m_Character.GetPDDamping(),   0.0f, 40.0f,  "%.1f");
        ImGui::SliderFloat("Push Impulse",   &m_PushStrength,               40.0f, 450.0f, "%.0f N*s");

        if (ImGui::Button("Push Right (+X)")) {
            m_Character.ApplyPushImpulse({ m_PushStrength, 10.0f, 0.0f });
        }
        ImGui::SameLine();
        if (ImGui::Button("Push Forward (+Z)")) {
            m_Character.ApplyPushImpulse({ 0.0f, 10.0f, m_PushStrength });
        }
        ImGui::SameLine();
        if (ImGui::Button("Ragdoll Drop")) {
            m_ControlMode = MotionControlMode::ManualPoseRagdoll;
            m_Character.GetPDStiffness() = 0.0f;
            m_Character.ApplyPushImpulse({ 60.0f, 0.0f, 40.0f });
        }
    }

    // Shared Morphology Conditioning (Phase 2 preview!)
    if (ImGui::CollapsingHeader("Shared Body Proportions (Morphology)", ImGuiTreeNodeFlags_DefaultOpen)) {
        BodyProportions props = m_Character.GetProportions();
        bool changed = false;

        if (ImGui::SmallButton("Average Human")) {
            props = { 1.0f, 1.0f, 1.0f, 1.0f, 72.0f };
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Tall Athlete")) {
            props = { 1.24f, 1.15f, 1.12f, 1.05f, 84.0f };
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Compact Heavy")) {
            props = { 0.84f, 0.88f, 0.92f, 1.10f, 98.0f };
            changed = true;
        }

        changed |= ImGui::SliderFloat("Height",     &props.HeightScale, 0.65f, 1.50f, "%.2fx");
        changed |= ImGui::SliderFloat("Leg Length", &props.LegScale,    0.75f, 1.35f, "%.2fx");
        changed |= ImGui::SliderFloat("Arm Length", &props.ArmScale,    0.75f, 1.35f, "%.2fx");
        changed |= ImGui::SliderFloat("Torso",      &props.TorsoScale,  0.75f, 1.35f, "%.2fx");
        changed |= ImGui::SliderFloat("Mass (kg)",  &props.TotalMass,   40.0f, 140.0f, "%.0f kg");

        if (changed) {
            m_Character.ApplyProportions(props);
        }
    }

    // BVH Importer & Trained Neural Policy Loader (Milestones 2 & 4)
    if (ImGui::CollapsingHeader("Trained Policy (Milestone 4) & BVH Importer")) {
        ImGui::InputText("Policy (.bin)", m_PolicyPathBuf, sizeof(m_PolicyPathBuf));
        if (ImGui::SmallButton("Load Trained MLP Policy")) {
            std::string err;
            if (m_Policy.LoadWeights(m_PolicyPathBuf, &err)) {
                m_UseNeuralPolicy = true;
                m_StatusMsg = "Loaded trained PyTorch MLP policy! Running live 60Hz inference.";
            } else {
                m_StatusMsg = err + " (Run training/neural_motion/train_ppo.py first)";
            }
        }
        if (m_Policy.IsLoaded()) {
            ImGui::SameLine();
            ImGui::Checkbox("Use Neural Policy", &m_UseNeuralPolicy);
        }
        ImGui::Separator();
        ImGui::InputText("BVH File", m_BvhPathBuf, sizeof(m_BvhPathBuf));
        if (ImGui::SmallButton("Load .BVH Clip")) {
            MotionClip loaded;
            if (MotionClip::LoadFromBVH(m_BvhPathBuf, loaded)) {
                m_Clips.push_back(std::move(loaded));
                m_ActiveClipIdx = static_cast<int>(m_Clips.size()) - 1;
                m_StatusMsg = "Loaded BVH clip successfully.";
            } else {
                m_StatusMsg = "Could not load BVH file (check path).";
            }
        }
        if (!m_StatusMsg.empty()) {
            ImGui::TextDisabled("%s", m_StatusMsg.c_str());
        }
    }

    // Live DeepMimic Telemetry
    if (ImGui::CollapsingHeader("Live RL Observation & Reward Telemetry", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("Foot Contacts:  L [%s]   R [%s]   | Upright: %.0f%%",
                    m_Character.HasLeftFootContact() ? "ON" : "--",
                    m_Character.HasRightFootContact() ? "ON" : "--",
                    m_Character.GetUprightScore() * 100.0f);
        ImGui::ProgressBar(std::clamp(m_LastReward.Imitation, 0.0f, 1.0f), ImVec2(-1, 16), "Imitation Reward");
        ImGui::ProgressBar(std::clamp(m_LastReward.Alive,     0.0f, 1.0f), ImVec2(-1, 16), "Balance / Alive");
        ImGui::TextDisabled("Total DeepMimic Reward: %.3f  (Energy: %.4f)", m_LastReward.Total, m_LastReward.Energy);
    }

    ImGui::End();
}

} // namespace LAEEB::Editor
