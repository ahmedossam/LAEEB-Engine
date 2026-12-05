#include "ProjectConfig.h"
#include "engine/core/Log.h"

#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace LAEEB {

bool ProjectConfig::Load(const std::string& filepath) {
    std::ifstream in(filepath);
    if (!in.is_open()) {
        LAEEB_LOG_INFO("ProjectConfig: No config file found at ", filepath, " (using defaults)");
        return false;
    }

    try {
        json j;
        in >> j;
        ProjectName     = j.value("ProjectName", ProjectName);
        LastOpenedScene = j.value("LastOpenedScene", LastOpenedScene);
        WindowWidth     = j.value("WindowWidth", WindowWidth);
        WindowHeight    = j.value("WindowHeight", WindowHeight);

        ShowHierarchy   = j.value("ShowHierarchy", ShowHierarchy);
        ShowInspector   = j.value("ShowInspector", ShowInspector);
        ShowConsole     = j.value("ShowConsole", ShowConsole);
        ShowPerformance     = j.value("ShowPerformance", ShowPerformance);
        ShowRenderGraph     = j.value("ShowRenderGraph", ShowRenderGraph);
        ShowShaderWorkbench = j.value("ShowShaderWorkbench", ShowShaderWorkbench);
        ShowViewport        = j.value("ShowViewport", ShowViewport);
        ShowStyleProfiles   = j.value("ShowStyleProfiles", ShowStyleProfiles);
        ShowPyroLab         = j.value("ShowPyroLab", ShowPyroLab);
        ShowLearningMode    = j.value("ShowLearningMode", ShowLearningMode);
        ShowAIAssistant     = j.value("ShowAIAssistant", ShowAIAssistant);

        LAEEB_LOG_INFO("ProjectConfig: Loaded preferences from ", filepath);
        return true;
    } catch (const std::exception& e) {
        LAEEB_LOG_WARN("ProjectConfig: Error parsing ", filepath, ": ", e.what());
        return false;
    }
}

bool ProjectConfig::Save(const std::string& filepath) const {
    json j;
    j["ProjectName"]     = ProjectName;
    j["LastOpenedScene"] = LastOpenedScene;
    j["WindowWidth"]     = WindowWidth;
    j["WindowHeight"]    = WindowHeight;

    j["ShowHierarchy"]       = ShowHierarchy;
    j["ShowInspector"]       = ShowInspector;
    j["ShowConsole"]         = ShowConsole;
    j["ShowPerformance"]     = ShowPerformance;
    j["ShowRenderGraph"]     = ShowRenderGraph;
    j["ShowShaderWorkbench"] = ShowShaderWorkbench;
    j["ShowViewport"]        = ShowViewport;
    j["ShowStyleProfiles"]   = ShowStyleProfiles;
    j["ShowPyroLab"]         = ShowPyroLab;
    j["ShowLearningMode"]    = ShowLearningMode;
    j["ShowAIAssistant"]     = ShowAIAssistant;

    std::ofstream out(filepath);
    if (!out.is_open()) {
        LAEEB_LOG_WARN("ProjectConfig: Failed to write config to ", filepath);
        return false;
    }

    out << j.dump(4);
    LAEEB_LOG_INFO("ProjectConfig: Saved preferences to ", filepath);
    return true;
}

} // namespace LAEEB
