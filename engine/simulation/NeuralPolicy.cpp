#include "NeuralPolicy.h"
#include "engine/core/Log.h"

#include <cmath>
#include <fstream>

namespace LAEEB {

    bool NeuralPolicy::LoadWeights(const std::filesystem::path& binPath, std::string* outError) {
        std::ifstream in(binPath, std::ios::binary);
        if (!in.is_open()) {
            if (outError) *outError = "Policy file not found: " + binPath.string();
            return false;
        }

        char magic[4]{};
        in.read(magic, 4);
        if (magic[0] != 'L' || magic[1] != 'M' || magic[2] != 'L' || magic[3] != 'P') {
            if (outError) *outError = "Invalid LAEEB policy header (expected 'LMLP').";
            return false;
        }

        uint32_t layerCount = 0;
        in.read(reinterpret_cast<char*>(&layerCount), sizeof(layerCount));
        in.read(reinterpret_cast<char*>(&m_ActionScale), sizeof(m_ActionScale));
        if (layerCount == 0 || layerCount > 16) {
            if (outError) *outError = "Invalid layer count in policy file.";
            return false;
        }

        std::vector<DenseLayer> layers(layerCount);
        for (uint32_t i = 0; i < layerCount; ++i) {
            auto& l = layers[i];
            in.read(reinterpret_cast<char*>(&l.InDim), sizeof(l.InDim));
            in.read(reinterpret_cast<char*>(&l.OutDim), sizeof(l.OutDim));
            l.Weights.resize(static_cast<size_t>(l.OutDim) * l.InDim);
            l.Bias.resize(l.OutDim);
            in.read(reinterpret_cast<char*>(l.Weights.data()), static_cast<std::streamsize>(l.Weights.size() * sizeof(float)));
            in.read(reinterpret_cast<char*>(l.Bias.data()),    static_cast<std::streamsize>(l.Bias.size() * sizeof(float)));
        }

        if (!in.good()) {
            if (outError) *outError = "Truncated or corrupted policy weights file.";
            return false;
        }

        m_Layers = std::move(layers);
        m_Loaded = true;
        LAEEB_LOG_INFO("NeuralPolicy: Loaded trained MLP (", m_Layers.size(), " layers) from ", binPath.string());
        return true;
    }

    std::array<float, NeuralPolicy::kObsDim> NeuralPolicy::BuildObservation(const HumanoidCharacter& character, float phaseRad) {
        std::array<float, kObsDim> obs{};
        size_t idx = 0;

        glm::vec3 rPos = character.GetRootPosition();
        glm::vec3 rRot = character.GetRootRotation();
        glm::vec3 rVel = character.GetRootVelocity();

        obs[idx++] = rPos.y;
        obs[idx++] = rRot.x; obs[idx++] = rRot.y; obs[idx++] = rRot.z;
        obs[idx++] = rVel.x; obs[idx++] = rVel.y; obs[idx++] = rVel.z;

        const auto& joints = character.GetJoints();
        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            obs[idx++] = joints[i].Angles.x;
            obs[idx++] = joints[i].Angles.y;
            obs[idx++] = joints[i].Angles.z;
        }
        for (size_t i = 0; i < kHumanoidJointCount; ++i) {
            obs[idx++] = joints[i].AngularVel.x;
            obs[idx++] = joints[i].AngularVel.y;
            obs[idx++] = joints[i].AngularVel.z;
        }

        obs[idx++] = std::sin(phaseRad);
        obs[idx++] = std::cos(phaseRad);

        const auto& p = character.GetProportions();
        obs[idx++] = p.HeightScale;
        obs[idx++] = p.LegScale;
        obs[idx++] = p.ArmScale;
        obs[idx++] = p.TotalMass / 72.0f;

        return obs;
    }

    void NeuralPolicy::EvaluateAndApply(HumanoidCharacter& character, float phaseRad) const {
        if (!m_Loaded || m_Layers.empty()) return;

        auto obsArr = BuildObservation(character, phaseRad);
        std::vector<float> curr(obsArr.begin(), obsArr.end());
        std::vector<float> next;

        for (size_t li = 0; li < m_Layers.size(); ++li) {
            const auto& l = m_Layers[li];
            if (curr.size() != l.InDim) return;
            next.resize(l.OutDim);

            bool isLast = (li + 1 == m_Layers.size());
            for (uint32_t o = 0; o < l.OutDim; ++o) {
                float sum = l.Bias[o];
                const float* wRow = l.Weights.data() + static_cast<size_t>(o) * l.InDim;
                for (uint32_t i = 0; i < l.InDim; ++i) {
                    sum += wRow[i] * curr[i];
                }
                if (isLast) {
                    next[o] = std::tanh(sum) * m_ActionScale;
                } else {
                    // ELU activation: x if x > 0 else exp(x) - 1
                    next[o] = (sum > 0.0f) ? sum : (std::exp(sum) - 1.0f);
                }
            }
            curr.swap(next);
        }

        if (curr.size() == kActionDim) {
            auto& joints = character.GetJoints();
            for (size_t i = 0; i < kHumanoidJointCount; ++i) {
                joints[i].TargetAngles = { curr[i * 3 + 0], curr[i * 3 + 1], curr[i * 3 + 2] };
            }
        }
    }

} // namespace LAEEB
