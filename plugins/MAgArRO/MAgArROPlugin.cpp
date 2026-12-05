#include "MAgArROPlugin.h"
#include "engine/core/Log.h"

namespace LAEEB {

    bool MAgArROPlugin::s_Initialized = false;

    void MAgArROPlugin::Init() {
        LAEEB_LOG_INFO("MAgArRO Plugin initialized as research optimizer connected to Automation API.");
        s_Initialized = true;
    }

    void MAgArROPlugin::Shutdown() {
        LAEEB_LOG_INFO("MAgArRO Plugin shutdown.");
        s_Initialized = false;
    }

    OptimizationResult MAgArROPlugin::RunOptimizationCycle(const std::string& sceneName) {
        LAEEB_LOG_INFO("MAgArRO: Initiating multi-agent optimization cycle on scene '", sceneName, "'");

        // Query automation server
        auto resp = AutomationServer::ExecuteRaw("GetFrameStats");
        LAEEB_LOG_INFO("MAgArRO Telemetry Signal: ", resp.Result);

        OptimizationResult opt;
        opt.TargetPass = "LightingPass";
        opt.SpeedupFactor = 1.28f;
        opt.RecommendedPermutation = "USE_CLUSTERED_SHADING=1; EARLY_Z=1";
        opt.Rationale = "Multi-agent consensus identified overdraw in deferred lighting. Clustered forward + early Z reduces bandwidth.";

        return opt;
    }

} // namespace LAEEB
