#pragma once

#include <string>
#include <cstdint>

namespace LAEEB {

struct ProjectConfig {
    std::string ProjectName     = "LAEEB Workbench";
    std::string LastOpenedScene = "assets/scenes/default.scene";
    uint32_t    WindowWidth     = 1280;
    uint32_t    WindowHeight    = 720;

    bool ShowHierarchy   = true;
    bool ShowInspector   = true;
    bool ShowConsole     = true;
    bool ShowPerformance     = true;
    bool ShowRenderGraph     = true;
    bool ShowShaderWorkbench = true;
    bool ShowViewport        = true;
    bool ShowStyleProfiles   = true;
    bool ShowPyroLab         = true;
    bool ShowLearningMode    = true;
    bool ShowAIAssistant     = true;

    bool Load(const std::string& filepath = "laeeb_config.json");
    bool Save(const std::string& filepath = "laeeb_config.json") const;
};

} // namespace LAEEB
