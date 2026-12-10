#pragma once

#include <glm.hpp>
#include <gtc/quaternion.hpp>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace LAEEB {

    enum class HumanoidJoint : uint32_t {
        Pelvis = 0,
        Torso,
        Head,
        LeftUpperArm,
        LeftForearm,
        RightUpperArm,
        RightForearm,
        LeftThigh,
        LeftShin,
        LeftFoot,
        RightThigh,
        RightShin,
        RightFoot,
        Count
    };

    constexpr size_t kHumanoidJointCount = static_cast<size_t>(HumanoidJoint::Count);

    struct BodyProportions {
        float HeightScale = 1.0f;
        float LegScale    = 1.0f;
        float ArmScale    = 1.0f;
        float TorsoScale  = 1.0f;
        float TotalMass   = 72.0f; // kg
    };

    struct JointState {
        std::string Name;
        int         ParentIndex = -1;
        glm::vec3   BaseOffset  { 0.0f };
        glm::vec3   BoneDir     { 0.0f, 1.0f, 0.0f }; // local direction of limb segment
        float       Length      = 0.3f;
        float       Radius      = 0.07f;
        float       Mass        = 4.0f;

        // Current & target Euler angles (radians: X=pitch, Y=yaw, Z=roll)
        glm::vec3   Angles       { 0.0f };
        glm::vec3   AngularVel   { 0.0f };
        glm::vec3   TargetAngles { 0.0f };
        glm::vec3   LastTorque   { 0.0f };
        glm::vec3   MinLimit     { -1.5f, -0.8f, -0.8f };
        glm::vec3   MaxLimit     {  1.5f,  0.8f,  0.8f };

        // Computed world transforms (updated via Forward Kinematics)
        glm::vec3   WorldJointPos { 0.0f };
        glm::mat4   WorldBoneMatrix { 1.0f }; // Capsule transform for rendering
    };

    enum class MotionControlMode {
        KinematicPlayback = 0,
        PDPhysicsTracking,
        ManualPoseRagdoll
    };

    struct RewardBreakdown {
        float Imitation = 0.0f;
        float Task      = 0.0f;
        float Alive     = 0.0f;
        float Energy    = 0.0f;
        float Total     = 0.0f;
    };

    /// Milestone 1: Articulated Physics Humanoid with PD Joint Control
    /// tau = kp * (theta_target - theta) - kd * theta_dot
    class HumanoidCharacter {
    public:
        HumanoidCharacter();

        void ResetStanding(const glm::vec3& position = { 0.0f, 0.0f, 2.2f });
        void ApplyProportions(const BodyProportions& props);
        void ApplyPushImpulse(const glm::vec3& worldImpulse);

        /// Step physics & PD joint controllers (called at fixed 60 Hz)
        void Step(float dt, MotionControlMode mode);

        /// Update world-space bone matrices for 3D rendering
        void UpdateForwardKinematics();

        /// Compute DeepMimic-style live reward telemetry against target pose
        RewardBreakdown ComputeReward(const glm::vec3& desiredVelocity) const;

        // Accessors
        std::array<JointState, kHumanoidJointCount>& GetJoints() { return m_Joints; }
        const std::array<JointState, kHumanoidJointCount>& GetJoints() const { return m_Joints; }

        BodyProportions& GetProportions() { return m_Proportions; }
        const BodyProportions& GetProportions() const { return m_Proportions; }

        glm::vec3 GetRootPosition() const { return m_RootPos; }
        void      SetRootPosition(const glm::vec3& pos) { m_RootPos = pos; }
        glm::vec3 GetRootVelocity() const { return m_RootVel; }
        glm::vec3 GetRootRotation() const { return m_RootRot; }
        void      SetRootRotation(const glm::vec3& rot) { m_RootRot = rot; }

        float& GetPDStiffness() { return m_Kp; }
        float& GetPDDamping()   { return m_Kd; }
        float  GetPDStiffness() const { return m_Kp; }
        float  GetPDDamping()   const { return m_Kd; }

        bool HasLeftFootContact()  const { return m_LeftFootContact; }
        bool HasRightFootContact() const { return m_RightFootContact; }
        float GetUprightScore()    const { return m_UprightScore; }
        void  SetGroundHeight(float y)   { m_GroundHeight = y; }
        float GetGroundHeight()    const { return m_GroundHeight; }

    private:
        void InitSkeletonTemplate();

        std::array<JointState, kHumanoidJointCount> m_Joints;
        BodyProportions m_Proportions;

        glm::vec3 m_RootPos       { 0.0f, 0.96f, 2.2f };
        glm::vec3 m_RootVel       { 0.0f };
        glm::vec3 m_RootRot       { 0.0f }; // Pitch, Yaw, Roll (radians)
        glm::vec3 m_RootAngVel    { 0.0f };
        float     m_NominalPelvisY = 0.96f;

        // PD controller gains
        float m_Kp = 140.0f;
        float m_Kd = 16.0f;

        bool  m_LeftFootContact  = true;
        bool  m_RightFootContact = true;
        float m_UprightScore     = 1.0f;
        float m_GroundHeight     = 0.0f;
    };

} // namespace LAEEB
