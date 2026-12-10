#include "HumanoidCharacter.h"

#include <gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace LAEEB {

    HumanoidCharacter::HumanoidCharacter() {
        InitSkeletonTemplate();
        ApplyProportions(m_Proportions);
        ResetStanding({ 0.0f, 0.0f, 2.2f });
    }

    void HumanoidCharacter::InitSkeletonTemplate() {
        auto set = [&](HumanoidJoint j, const char* name, int parent,
                       glm::vec3 offset, glm::vec3 dir, float len, float rad, float mass,
                       glm::vec3 minLim, glm::vec3 maxLim) {
            auto& s = m_Joints[static_cast<size_t>(j)];
            s.Name        = name;
            s.ParentIndex = parent;
            s.BaseOffset  = offset;
            s.BoneDir     = glm::normalize(dir);
            s.Length      = len;
            s.Radius      = rad;
            s.Mass        = mass;
            s.MinLimit    = minLim;
            s.MaxLimit    = maxLim;
        };

        using J = HumanoidJoint;
        set(J::Pelvis,        "Pelvis",        -1,                   {  0.00f,  0.00f, 0.00f }, {  0,  1, 0 }, 0.18f, 0.13f, 12.0f, {-0.8f,-1.5f,-0.8f}, {0.8f,1.5f,0.8f});
        set(J::Torso,         "Torso",         (int)J::Pelvis,       {  0.00f,  0.14f, 0.00f }, {  0,  1, 0 }, 0.44f, 0.14f, 22.0f, {-0.6f,-0.7f,-0.5f}, {0.7f,0.7f,0.5f});
        set(J::Head,          "Head",          (int)J::Torso,        {  0.00f,  0.46f, 0.00f }, {  0,  1, 0 }, 0.22f, 0.11f,  5.0f, {-0.6f,-0.9f,-0.4f}, {0.6f,0.9f,0.4f});

        set(J::LeftUpperArm,  "LeftUpperArm",  (int)J::Torso,        { -0.22f,  0.38f, 0.00f }, {  0, -1, 0 }, 0.30f, 0.055f, 2.8f, {-2.2f,-1.0f,-0.4f}, {1.6f,1.0f,2.2f});
        set(J::LeftForearm,   "LeftForearm",   (int)J::LeftUpperArm, {  0.00f, -0.30f, 0.00f }, {  0, -1, 0 }, 0.27f, 0.045f, 2.0f, {-2.3f,-0.4f,-0.2f}, {0.05f,0.4f,0.2f});

        set(J::RightUpperArm, "RightUpperArm", (int)J::Torso,        {  0.22f,  0.38f, 0.00f }, {  0, -1, 0 }, 0.30f, 0.055f, 2.8f, {-2.2f,-1.0f,-2.2f}, {1.6f,1.0f,0.4f});
        set(J::RightForearm,  "RightForearm",  (int)J::RightUpperArm,{  0.00f, -0.30f, 0.00f }, {  0, -1, 0 }, 0.27f, 0.045f, 2.0f, {-2.3f,-0.4f,-0.2f}, {0.05f,0.4f,0.2f});

        set(J::LeftThigh,     "LeftThigh",     (int)J::Pelvis,       { -0.11f, -0.04f, 0.00f }, {  0, -1, 0 }, 0.43f, 0.080f, 7.5f, {-1.6f,-0.5f,-0.4f}, {1.2f,0.5f,0.7f});
        set(J::LeftShin,      "LeftShin",      (int)J::LeftThigh,    {  0.00f, -0.43f, 0.00f }, {  0, -1, 0 }, 0.42f, 0.062f, 4.5f, {-0.05f,-0.2f,-0.2f},{2.3f,0.2f,0.2f});
        set(J::LeftFoot,      "LeftFoot",      (int)J::LeftShin,     {  0.00f, -0.42f, 0.00f }, {  0,  0, 1 }, 0.20f, 0.045f, 1.2f, {-0.7f,-0.3f,-0.3f}, {0.8f,0.3f,0.3f});

        set(J::RightThigh,    "RightThigh",    (int)J::Pelvis,       {  0.11f, -0.04f, 0.00f }, {  0, -1, 0 }, 0.43f, 0.080f, 7.5f, {-1.6f,-0.5f,-0.7f}, {1.2f,0.5f,0.4f});
        set(J::RightShin,     "RightShin",     (int)J::RightThigh,   {  0.00f, -0.43f, 0.00f }, {  0, -1, 0 }, 0.42f, 0.062f, 4.5f, {-0.05f,-0.2f,-0.2f},{2.3f,0.2f,0.2f});
        set(J::RightFoot,     "RightFoot",     (int)J::RightShin,    {  0.00f, -0.42f, 0.00f }, {  0,  0, 1 }, 0.20f, 0.045f, 1.2f, {-0.7f,-0.3f,-0.3f}, {0.8f,0.3f,0.3f});
    }

    void HumanoidCharacter::ApplyProportions(const BodyProportions& props) {
        m_Proportions = props;
        InitSkeletonTemplate();

        const float h = std::clamp(props.HeightScale, 0.6f, 1.6f);
        const float l = std::clamp(props.LegScale,    0.7f, 1.4f);
        const float a = std::clamp(props.ArmScale,    0.7f, 1.4f);
        const float t = std::clamp(props.TorsoScale,  0.7f, 1.4f);
        const float mScale = std::clamp(props.TotalMass / 72.0f, 0.4f, 2.5f);

        using J = HumanoidJoint;
        auto scaleJoint = [&](J j, float lenMul, float radMul) {
            auto& s = m_Joints[static_cast<size_t>(j)];
            s.Length *= lenMul;
            s.Radius *= radMul;
            s.Mass   *= mScale;
        };

        scaleJoint(J::Pelvis, h, h * std::sqrt(mScale));
        scaleJoint(J::Torso,  h * t, h * std::sqrt(mScale));
        scaleJoint(J::Head,   h, h);

        scaleJoint(J::LeftUpperArm,  h * a, h);
        scaleJoint(J::LeftForearm,   h * a, h);
        scaleJoint(J::RightUpperArm, h * a, h);
        scaleJoint(J::RightForearm,  h * a, h);

        scaleJoint(J::LeftThigh,  h * l, h * std::sqrt(mScale));
        scaleJoint(J::LeftShin,   h * l, h);
        scaleJoint(J::LeftFoot,   h * l, h);
        scaleJoint(J::RightThigh, h * l, h * std::sqrt(mScale));
        scaleJoint(J::RightShin,  h * l, h);
        scaleJoint(J::RightFoot,  h * l, h);

        // Update child offsets to match scaled parent lengths
        m_Joints[(size_t)J::Torso].BaseOffset         = {  0.00f,  0.14f * h, 0.0f };
        m_Joints[(size_t)J::Head].BaseOffset          = {  0.00f,  m_Joints[(size_t)J::Torso].Length + 0.02f * h, 0.0f };
        m_Joints[(size_t)J::LeftUpperArm].BaseOffset  = { -0.22f * h, m_Joints[(size_t)J::Torso].Length * 0.86f, 0.0f };
        m_Joints[(size_t)J::RightUpperArm].BaseOffset = {  0.22f * h, m_Joints[(size_t)J::Torso].Length * 0.86f, 0.0f };
        m_Joints[(size_t)J::LeftForearm].BaseOffset   = {  0.0f, -m_Joints[(size_t)J::LeftUpperArm].Length, 0.0f };
        m_Joints[(size_t)J::RightForearm].BaseOffset  = {  0.0f, -m_Joints[(size_t)J::RightUpperArm].Length, 0.0f };

        m_Joints[(size_t)J::LeftThigh].BaseOffset     = { -0.11f * h, -0.04f * h, 0.0f };
        m_Joints[(size_t)J::RightThigh].BaseOffset    = {  0.11f * h, -0.04f * h, 0.0f };
        m_Joints[(size_t)J::LeftShin].BaseOffset      = {  0.0f, -m_Joints[(size_t)J::LeftThigh].Length, 0.0f };
        m_Joints[(size_t)J::RightShin].BaseOffset     = {  0.0f, -m_Joints[(size_t)J::RightThigh].Length, 0.0f };
        m_Joints[(size_t)J::LeftFoot].BaseOffset      = {  0.0f, -m_Joints[(size_t)J::LeftShin].Length, 0.0f };
        m_Joints[(size_t)J::RightFoot].BaseOffset     = {  0.0f, -m_Joints[(size_t)J::RightShin].Length, 0.0f };

        m_NominalPelvisY = m_Joints[(size_t)J::LeftThigh].Length
                         + m_Joints[(size_t)J::LeftShin].Length
                         + 0.08f * h;
        UpdateForwardKinematics();
    }

    void HumanoidCharacter::ResetStanding(const glm::vec3& position) {
        m_RootPos    = { position.x, m_NominalPelvisY, position.z };
        m_RootVel    = { 0.0f, 0.0f, 0.0f };
        m_RootRot    = { 0.0f, 0.0f, 0.0f };
        m_RootAngVel = { 0.0f, 0.0f, 0.0f };

        for (auto& j : m_Joints) {
            j.Angles       = { 0.0f, 0.0f, 0.0f };
            j.AngularVel   = { 0.0f, 0.0f, 0.0f };
            j.TargetAngles = { 0.0f, 0.0f, 0.0f };
            j.LastTorque   = { 0.0f, 0.0f, 0.0f };
        }
        UpdateForwardKinematics();
    }

    void HumanoidCharacter::ApplyPushImpulse(const glm::vec3& worldImpulse) {
        float invMass = 1.0f / std::max(m_Proportions.TotalMass, 10.0f);
        m_RootVel    += worldImpulse * invMass;
        // Induce realistic torso/root pitch & roll stumble torque from push
        m_RootAngVel.x += worldImpulse.z * invMass * 0.55f;
        m_RootAngVel.z -= worldImpulse.x * invMass * 0.55f;
    }

    void HumanoidCharacter::Step(float dt, MotionControlMode mode) {
        dt = std::clamp(dt, 0.001f, 0.033f);

        if (mode == MotionControlMode::KinematicPlayback) {
            for (auto& j : m_Joints) {
                j.AngularVel = (j.TargetAngles - j.Angles) / dt;
                j.Angles     = j.TargetAngles;
                j.LastTorque = { 0.0f, 0.0f, 0.0f };
            }
            m_RootPos.y = m_NominalPelvisY;
            UpdateForwardKinematics();
            return;
        }

        // PD Joint Control: tau = kp * (theta_target - theta) - kd * theta_dot
        const float kp = (mode == MotionControlMode::ManualPoseRagdoll && m_Kp < 1.0f) ? 0.0f : m_Kp;
        const float kd = m_Kd;

        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            auto& j = m_Joints[i];
            float inertia = std::max(0.08f, j.Mass * j.Length * j.Length * 0.35f);
            glm::vec3 err = j.TargetAngles - j.Angles;
            glm::vec3 tau = kp * err - kd * j.AngularVel;
            // Clamp realistic max motor torque
            tau = glm::clamp(tau, glm::vec3(-180.0f), glm::vec3(180.0f));
            j.LastTorque = tau;

            glm::vec3 alpha = tau / inertia;
            // Add subtle gravity sag when stiffness is low (ragdoll effect)
            if (kp < 35.0f && i > 0) {
                alpha.x += 4.5f * (1.0f - kp / 35.0f);
            }

            j.AngularVel += alpha * dt;
            j.AngularVel *= std::exp(-1.5f * dt);
            j.Angles     += j.AngularVel * dt;
            j.Angles      = glm::clamp(j.Angles, j.MinLimit, j.MaxLimit);
        }

        // Root articulated balance + gravity + ground contact
        const float gravity = 9.81f;
        m_RootVel.y -= gravity * dt;

        // Active balance support when PD stiffness is active and character is upright
        float balanceStrength = std::clamp(kp / 120.0f, 0.0f, 1.5f);
        glm::vec3 targetRootRot = m_Joints[0].TargetAngles;
        glm::vec3 rootRotErr    = targetRootRot - m_RootRot;
        m_RootAngVel += (rootRotErr * (32.0f * balanceStrength) - m_RootAngVel * 6.5f) * dt;
        m_RootRot    += m_RootAngVel * dt;

        m_UprightScore = std::clamp(std::cos(m_RootRot.x) * std::cos(m_RootRot.z), 0.0f, 1.0f);

        // Pelvis vertical spring-damper simulating leg ground reaction forces (adapts to Jolt terrain height!)
        if (balanceStrength > 0.15f && m_UprightScore > 0.55f) {
            float targetY = m_GroundHeight + m_NominalPelvisY;
            float heightErr = targetY - m_RootPos.y;
            float supportAccel = heightErr * (110.0f * balanceStrength) - m_RootVel.y * 14.0f;
            m_RootVel.y += (gravity + supportAccel) * dt;
        }

        // Horizontal ground friction
        m_RootVel.x *= std::exp(-3.2f * dt);
        m_RootVel.z *= std::exp(-3.2f * dt);
        m_RootPos   += m_RootVel * dt;

        // Ground collision plane (y = m_GroundHeight from Jolt raycast)
        float minPelvisY = m_GroundHeight + 0.18f * m_Proportions.HeightScale;
        if (m_RootPos.y < minPelvisY) {
            m_RootPos.y = minPelvisY;
            if (m_RootVel.y < 0.0f) m_RootVel.y = 0.0f;
            m_RootVel.x *= 0.85f;
            m_RootVel.z *= 0.85f;
        }

        UpdateForwardKinematics();
    }

    void HumanoidCharacter::UpdateForwardKinematics() {
        std::array<glm::mat4, kHumanoidJointCount> worldRotPos;

        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            auto& j = m_Joints[i];
            glm::mat4 localRot = glm::mat4_cast(glm::quat(j.Angles));

            if (j.ParentIndex < 0) {
                glm::mat4 rootRotMat = glm::mat4_cast(glm::quat(m_RootRot));
                worldRotPos[i] = glm::translate(glm::mat4(1.0f), m_RootPos) * rootRotMat * localRot;
            } else {
                glm::mat4 parentMat = worldRotPos[static_cast<size_t>(j.ParentIndex)];
                worldRotPos[i] = parentMat * glm::translate(glm::mat4(1.0f), j.BaseOffset) * localRot;
            }

            j.WorldJointPos = glm::vec3(worldRotPos[i][3]);

            // Align unit capsule (which extends along Y from -0.6 to +0.6, radius 0.25) with BoneDir & Length
            glm::vec3 boneCenterLocal = j.BoneDir * (j.Length * 0.5f);
            glm::mat4 alignRot(1.0f);
            if (std::abs(j.BoneDir.z) > 0.5f) {
                alignRot = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            }
            float scaleXZ = j.Radius / 0.25f;
            float scaleY  = j.Length / 1.20f;
            j.WorldBoneMatrix = worldRotPos[i]
                              * glm::translate(glm::mat4(1.0f), boneCenterLocal)
                              * alignRot
                              * glm::scale(glm::mat4(1.0f), glm::vec3(scaleXZ, scaleY, scaleXZ));
        }

        // Evaluate foot contact flags against Jolt terrain height
        float lFootY = m_Joints[(size_t)HumanoidJoint::LeftFoot].WorldJointPos.y;
        float rFootY = m_Joints[(size_t)HumanoidJoint::RightFoot].WorldJointPos.y;
        m_LeftFootContact  = (lFootY <= m_GroundHeight + 0.14f);
        m_RightFootContact = (rFootY <= m_GroundHeight + 0.14f);

        // Gently snap ground support so feet never sink below terrain surface
        float lowestY = std::min(lFootY, rFootY) - 0.04f;
        if (lowestY < m_GroundHeight) {
            float lift = m_GroundHeight - lowestY;
            m_RootPos.y += lift;
            for (auto& j : m_Joints) {
                j.WorldJointPos.y      += lift;
                j.WorldBoneMatrix[3].y += lift;
            }
        }
    }

    RewardBreakdown HumanoidCharacter::ComputeReward(const glm::vec3& desiredVelocity) const {
        RewardBreakdown r;
        float poseErrSq = 0.0f;
        float torqueSq  = 0.0f;
        for (const auto& j : m_Joints) {
            glm::vec3 diff = j.TargetAngles - j.Angles;
            poseErrSq += glm::dot(diff, diff);
            torqueSq  += glm::dot(j.LastTorque, j.LastTorque);
        }

        r.Imitation = std::exp(-2.0f * poseErrSq);
        glm::vec3 velDiff = desiredVelocity - m_RootVel;
        r.Task      = std::exp(-1.5f * glm::dot(velDiff, velDiff));
        r.Alive     = m_UprightScore;
        r.Energy    = -0.00002f * torqueSq;

        r.Total = 0.55f * r.Imitation + 0.25f * r.Task + 0.20f * r.Alive + r.Energy;
        return r;
    }

} // namespace LAEEB
