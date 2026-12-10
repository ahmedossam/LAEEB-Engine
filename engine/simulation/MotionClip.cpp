#include "MotionClip.h"
#include "engine/core/Log.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace LAEEB {

    namespace {
        constexpr float kTwoPi = 6.2831853071795864769f;
    }

    void MotionClip::ApplyTargetPose(float timeSeconds, HumanoidCharacter& character, bool applyRootMotion) const {
        if (Frames.empty() || FrameRate <= 0.0f) return;

        float duration = GetDuration();
        float wrapped  = std::fmod(std::max(0.0f, timeSeconds), duration);
        float exactF   = wrapped * FrameRate;
        size_t idx0    = static_cast<size_t>(exactF) % Frames.size();
        size_t idx1    = (idx0 + 1) % Frames.size();
        float alpha    = exactF - std::floor(exactF);

        const auto& f0 = Frames[idx0];
        const auto& f1 = Frames[idx1];

        auto& joints = character.GetJoints();
        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            joints[i].TargetAngles = glm::mix(f0.JointRotations[i], f1.JointRotations[i], alpha);
        }

        if (applyRootMotion) {
            glm::vec3 rootRot = glm::mix(f0.RootRotation, f1.RootRotation, alpha);
            character.SetRootRotation(rootRot);
        }
    }

    void MotionClip::ApplyBlendedPose(const MotionClip& clipA, const MotionClip& clipB,
                                      float alpha, float timeSeconds, HumanoidCharacter& character) {
        if (clipA.Frames.empty() || clipB.Frames.empty()) return;
        alpha = std::clamp(alpha, 0.0f, 1.0f);

        auto sampleAt = [&](const MotionClip& c, std::array<glm::vec3, kHumanoidJointCount>& out) {
            float dur = std::max(c.GetDuration(), 0.01f);
            float w   = std::fmod(std::max(0.0f, timeSeconds), dur) * c.FrameRate;
            size_t i0 = static_cast<size_t>(w) % c.Frames.size();
            size_t i1 = (i0 + 1) % c.Frames.size();
            float a   = w - std::floor(w);
            for (size_t j = 0; j < kHumanoidJointCount; ++j) {
                out[j] = glm::mix(c.Frames[i0].JointRotations[j], c.Frames[i1].JointRotations[j], a);
            }
        };

        std::array<glm::vec3, kHumanoidJointCount> pA{}, pB{};
        sampleAt(clipA, pA);
        sampleAt(clipB, pB);

        auto& joints = character.GetJoints();
        for (size_t j = 0; j < kHumanoidJointCount; ++j) {
            joints[j].TargetAngles = glm::mix(pA[j], pB[j], alpha);
        }
    }

    MotionClip MotionClip::CreateCrouchClip(float cycleSeconds, float fps) {
        MotionClip clip;
        clip.Name         = "Crouch Stealth";
        clip.FrameRate    = fps;
        clip.ForwardSpeed = 0.75f;
        size_t count = static_cast<size_t>(cycleSeconds * fps);
        clip.Frames.resize(count);

        using J = HumanoidJoint;
        for (size_t i = 0; i < count; ++i) {
            float phase = (static_cast<float>(i) / static_cast<float>(count)) * kTwoPi;
            float s = std::sin(phase);
            MotionFrame f;
            f.JointRotations[(size_t)J::Pelvis]        = {  0.22f, s * 0.06f, 0.0f };
            f.JointRotations[(size_t)J::Torso]         = {  0.28f, -s * 0.10f, 0.0f };
            f.JointRotations[(size_t)J::Head]          = { -0.30f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftThigh]     = { -0.68f + s * 0.30f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftShin]      = {  1.25f - s * 0.25f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftFoot]      = { -0.35f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightThigh]    = { -0.68f - s * 0.30f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightShin]     = {  1.25f + s * 0.25f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightFoot]     = { -0.35f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftUpperArm]  = { -0.25f - s * 0.25f, 0.0f,  0.16f };
            f.JointRotations[(size_t)J::LeftForearm]   = { -0.95f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightUpperArm] = { -0.25f + s * 0.25f, 0.0f, -0.16f };
            f.JointRotations[(size_t)J::RightForearm]  = { -0.95f, 0.0f, 0.0f };
            clip.Frames[i] = f;
        }
        return clip;
    }

    MotionClip MotionClip::CreateWalkClip(float cycleSeconds, float fps) {
        MotionClip clip;
        clip.Name         = "Walk Forward";
        clip.FrameRate    = fps;
        clip.ForwardSpeed = 1.45f;

        size_t count = static_cast<size_t>(cycleSeconds * fps);
        clip.Frames.resize(count);

        using J = HumanoidJoint;
        for (size_t i = 0; i < count; ++i) {
            float phase = (static_cast<float>(i) / static_cast<float>(count)) * kTwoPi;
            float s  = std::sin(phase);
            float c  = std::cos(phase);
            float s2 = std::sin(phase * 2.0f);

            MotionFrame f;
            f.RootRotation = { 0.04f, s * 0.06f, -s * 0.03f };
            f.JointRotations[(size_t)J::Pelvis] = { 0.03f, s * 0.08f, -s * 0.03f };
            f.JointRotations[(size_t)J::Torso]  = { 0.06f, -s * 0.14f, s * 0.04f };
            f.JointRotations[(size_t)J::Head]   = { -0.04f, s * 0.06f, 0.0f };

            // Legs: opposite-phase hip swing + knee flexion during swing phase
            float lSwing = std::max(0.0f, -c);
            float rSwing = std::max(0.0f,  c);
            f.JointRotations[(size_t)J::LeftThigh]  = {  s * 0.52f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftShin]   = {  0.12f + lSwing * 0.92f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftFoot]   = { -s * 0.22f, 0.0f, 0.0f };

            f.JointRotations[(size_t)J::RightThigh] = { -s * 0.52f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightShin]  = {  0.12f + rSwing * 0.92f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightFoot]  = {  s * 0.22f, 0.0f, 0.0f };

            // Counter-swinging arms with natural elbow bend
            f.JointRotations[(size_t)J::LeftUpperArm]  = { -s * 0.45f, 0.0f,  0.10f };
            f.JointRotations[(size_t)J::LeftForearm]   = { -0.35f - std::max(0.0f, -s) * 0.35f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightUpperArm] = {  s * 0.45f, 0.0f, -0.10f };
            f.JointRotations[(size_t)J::RightForearm]  = { -0.35f - std::max(0.0f,  s) * 0.35f, 0.0f, 0.0f };

            f.LeftFootContact  = (lSwing < 0.15f);
            f.RightFootContact = (rSwing < 0.15f);
            f.RootOffset       = { 0.0f, s2 * 0.025f, 0.0f };

            clip.Frames[i] = f;
        }
        return clip;
    }

    MotionClip MotionClip::CreateJogClip(float cycleSeconds, float fps) {
        MotionClip clip;
        clip.Name         = "Jog / Run";
        clip.FrameRate    = fps;
        clip.ForwardSpeed = 3.2f;

        size_t count = static_cast<size_t>(cycleSeconds * fps);
        clip.Frames.resize(count);

        using J = HumanoidJoint;
        for (size_t i = 0; i < count; ++i) {
            float phase = (static_cast<float>(i) / static_cast<float>(count)) * kTwoPi;
            float s  = std::sin(phase);
            float c  = std::cos(phase);
            float lSwing = std::max(0.0f, -c);
            float rSwing = std::max(0.0f,  c);

            MotionFrame f;
            f.RootRotation = { 0.16f, s * 0.10f, -s * 0.04f };
            f.JointRotations[(size_t)J::Pelvis] = { 0.10f, s * 0.10f, -s * 0.04f };
            f.JointRotations[(size_t)J::Torso]  = { 0.14f, -s * 0.22f, s * 0.05f };
            f.JointRotations[(size_t)J::Head]   = { -0.12f, s * 0.10f, 0.0f };

            f.JointRotations[(size_t)J::LeftThigh]  = {  s * 0.88f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftShin]   = {  0.22f + lSwing * 1.45f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::LeftFoot]   = { -s * 0.30f, 0.0f, 0.0f };

            f.JointRotations[(size_t)J::RightThigh] = { -s * 0.88f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightShin]  = {  0.22f + rSwing * 1.45f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightFoot]  = {  s * 0.30f, 0.0f, 0.0f };

            f.JointRotations[(size_t)J::LeftUpperArm]  = { -s * 0.85f, 0.0f,  0.14f };
            f.JointRotations[(size_t)J::LeftForearm]   = { -1.25f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightUpperArm] = {  s * 0.85f, 0.0f, -0.14f };
            f.JointRotations[(size_t)J::RightForearm]  = { -1.25f, 0.0f, 0.0f };

            f.LeftFootContact  = (lSwing < 0.08f);
            f.RightFootContact = (rSwing < 0.08f);
            clip.Frames[i] = f;
        }
        return clip;
    }

    MotionClip MotionClip::CreateIdleClip(float cycleSeconds, float fps) {
        MotionClip clip;
        clip.Name         = "Idle / Balance";
        clip.FrameRate    = fps;
        clip.ForwardSpeed = 0.0f;

        size_t count = static_cast<size_t>(cycleSeconds * fps);
        clip.Frames.resize(count);

        using J = HumanoidJoint;
        for (size_t i = 0; i < count; ++i) {
            float phase = (static_cast<float>(i) / static_cast<float>(count)) * kTwoPi;
            float breath = std::sin(phase);

            MotionFrame f;
            f.JointRotations[(size_t)J::Torso]         = { breath * 0.03f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::Head]          = { -breath * 0.02f, std::sin(phase * 0.5f) * 0.08f, 0.0f };
            f.JointRotations[(size_t)J::LeftUpperArm]  = { 0.04f, 0.0f,  0.12f + breath * 0.02f };
            f.JointRotations[(size_t)J::RightUpperArm] = { 0.04f, 0.0f, -0.12f - breath * 0.02f };
            f.JointRotations[(size_t)J::LeftForearm]   = { -0.22f, 0.0f, 0.0f };
            f.JointRotations[(size_t)J::RightForearm]  = { -0.22f, 0.0f, 0.0f };
            f.LeftFootContact  = true;
            f.RightFootContact = true;
            clip.Frames[i] = f;
        }
        return clip;
    }

    bool MotionClip::LoadFromBVH(const std::filesystem::path& filepath, MotionClip& outClip) {
        std::ifstream in(filepath);
        if (!in.is_open()) {
            LAEEB_LOG_WARN("MotionClip::LoadFromBVH: Could not open ", filepath.string());
            return false;
        }

        outClip = {};
        outClip.Name = filepath.stem().string();
        outClip.FrameRate = 30.0f;

        std::string line;
        bool inMotion = false;
        float frameTime = 1.0f / 30.0f;

        while (std::getline(in, line)) {
            std::istringstream ss(line);
            std::string tok;
            ss >> tok;
            if (tok.empty()) continue;

            if (tok == "MOTION") {
                inMotion = true;
                continue;
            }
            if (!inMotion) continue;

            if (tok == "Frames:") {
                continue;
            } else if (tok == "Frame") {
                std::string t2;
                ss >> t2 >> frameTime;
                if (frameTime > 1e-5f) outClip.FrameRate = 1.0f / frameTime;
                continue;
            }

            // Parse numeric channel values for this frame
            std::vector<float> vals;
            try {
                vals.push_back(std::stof(tok));
                float v = 0.0f;
                while (ss >> v) vals.push_back(v);
            } catch (...) {
                continue;
            }

            if (vals.size() >= 6) {
                MotionFrame f;
                f.RootOffset   = { vals[0] * 0.01f, vals[1] * 0.01f, vals[2] * 0.01f };
                f.RootRotation = glm::radians(glm::vec3(vals[4], vals[3], vals[5]));

                // Map subsequent 3-DOF rotation triplets across the shared humanoid joints
                size_t offset = 6;
                for (size_t j = 0; j < kHumanoidJointCount && offset + 2 < vals.size(); ++j, offset += 3) {
                    f.JointRotations[j] = glm::radians(glm::vec3(vals[offset + 1], vals[offset], vals[offset + 2]));
                }
                outClip.Frames.push_back(f);
            }
        }

        if (outClip.Frames.empty()) {
            LAEEB_LOG_WARN("MotionClip::LoadFromBVH: No frames parsed from ", filepath.string());
            return false;
        }

        LAEEB_LOG_INFO("MotionClip: Loaded BVH '", outClip.Name, "' (", outClip.Frames.size(), " frames @ ", outClip.FrameRate, " Hz)");
        return true;
    }

} // namespace LAEEB
