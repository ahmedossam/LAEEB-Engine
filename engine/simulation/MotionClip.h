#pragma once

#include "HumanoidCharacter.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace LAEEB {

    struct MotionFrame {
        glm::vec3 RootOffset{ 0.0f };
        glm::vec3 RootRotation{ 0.0f };
        std::array<glm::vec3, kHumanoidJointCount> JointRotations{};
        bool LeftFootContact  = true;
        bool RightFootContact = true;
    };

    /// Milestone 2: Reference Motion Clip + BVH Importer + Smooth Keyframe Sampler
    class MotionClip {
    public:
        std::string Name      = "Walk";
        float       FrameRate = 60.0f;
        float       ForwardSpeed = 1.4f; // m/s
        std::vector<MotionFrame> Frames;

        float GetDuration() const {
            return (FrameRate > 0.0f && !Frames.empty())
                ? static_cast<float>(Frames.size()) / FrameRate
                : 0.0f;
        }

        /// Sample interpolated target pose at timeSeconds and apply to character's TargetAngles
        void ApplyTargetPose(float timeSeconds, HumanoidCharacter& character, bool applyRootMotion = false) const;

        /// Milestone 6: Smooth Latent Skill Blending between two reference clips (alpha in [0,1])
        static void ApplyBlendedPose(const MotionClip& clipA, const MotionClip& clipB,
                                     float alpha, float timeSeconds, HumanoidCharacter& character);

        /// Built-in procedural biomechanical reference clips
        static MotionClip CreateWalkClip(float cycleSeconds = 1.05f, float fps = 60.0f);
        static MotionClip CreateJogClip(float cycleSeconds = 0.68f, float fps = 60.0f);
        static MotionClip CreateIdleClip(float cycleSeconds = 2.4f, float fps = 60.0f);
        static MotionClip CreateCrouchClip(float cycleSeconds = 1.35f, float fps = 60.0f);

        /// Load standard .bvh motion capture file (CMU / Mixamo)
        static bool LoadFromBVH(const std::filesystem::path& filepath, MotionClip& outClip);
    };

} // namespace LAEEB
