#pragma once

#include "engine/simulation/HumanoidCharacter.h"
#include "engine/simulation/MotionClip.h"
#include "engine/simulation/NeuralPolicy.h"
#include <vector>
#include <string>

namespace LAEEB::Editor {

class NeuralMotionPanel {
public:
    NeuralMotionPanel();

    void OnFixedUpdate(float fixedDt);
    void Draw();

    HumanoidCharacter& GetCharacter() { return m_Character; }
    const HumanoidCharacter& GetCharacter() const { return m_Character; }
    bool IsVisible() const { return m_ShowHumanoid; }

private:
    HumanoidCharacter       m_Character;
    NeuralPolicy            m_Policy;
    bool                    m_UseNeuralPolicy = false;
    char                    m_PolicyPathBuf[256] = "assets/models/shared_motion_policy.bin";
    std::vector<MotionClip> m_Clips;
    int                     m_ActiveClipIdx = 0;
    MotionControlMode       m_ControlMode   = MotionControlMode::PDPhysicsTracking;

    bool  m_ShowHumanoid  = true;
    bool  m_IsPlaying     = true;
    bool  m_UseLatentSkill = false;
    float m_LatentSkillZ   = 1.0f; // 0=Idle, 1=Walk, 2=Jog, 3=Crouch
    float m_PlaybackTime  = 0.0f;
    float m_PlaybackSpeed = 1.0f;
    float m_PushStrength  = 180.0f;

    char m_BvhPathBuf[256] = "assets/motions/walk.bvh";
    std::string m_StatusMsg;
    RewardBreakdown m_LastReward;
};

} // namespace LAEEB::Editor
