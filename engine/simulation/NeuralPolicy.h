#pragma once

#include "HumanoidCharacter.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace LAEEB {

    /// Milestone 4: Native C++20 Real-Time Neural Motion Policy Evaluator
    /// Executes the exact 3-layer MLP trained by training/neural_motion/train_ppo.py
    /// (91 -> 256 ELU -> 256 ELU -> 39 Tanh * 2.2) in <0.05 ms with zero external DLLs.
    class NeuralPolicy {
    public:
        static constexpr size_t kObsDim    = 91;
        static constexpr size_t kActionDim = 39;

        bool LoadWeights(const std::filesystem::path& binPath, std::string* outError = nullptr);
        bool IsLoaded() const { return m_Loaded; }

        /// Build the 91-float observation vector from current humanoid state + phase + morphology
        static std::array<float, kObsDim> BuildObservation(const HumanoidCharacter& character, float phaseRad);

        /// Run MLP forward pass and write the 39 target joint angles to the humanoid's PD controller
        void EvaluateAndApply(HumanoidCharacter& character, float phaseRad) const;

    private:
        struct DenseLayer {
            uint32_t InDim  = 0;
            uint32_t OutDim = 0;
            std::vector<float> Weights; // [OutDim * InDim] row-major
            std::vector<float> Bias;    // [OutDim]
        };

        std::vector<DenseLayer> m_Layers;
        float m_ActionScale = 2.2f;
        bool  m_Loaded      = false;
    };

} // namespace LAEEB
