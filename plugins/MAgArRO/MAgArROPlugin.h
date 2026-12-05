#pragma once

#include "engine/automation/AutomationServer.h"
#include <string>
#include <vector>

namespace LAEEB {

    struct OptimizationResult {
        std::string TargetPass;
        float SpeedupFactor = 1.0f;
        std::string RecommendedPermutation;
        std::string Rationale;
    };

    class MAgArROPlugin {
    public:
        static void Init();
        static void Shutdown();

        // Multi-Agent optimization loop: queries scene/renderer stats and proposes optimal shader permutations
        static OptimizationResult RunOptimizationCycle(const std::string& sceneName);

    private:
        static bool s_Initialized;
    };

} // namespace LAEEB
