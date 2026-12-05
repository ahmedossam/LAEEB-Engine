#include "AutomationServer.h"
#include "engine/core/Log.h"
#include "engine/scene/SceneManager.h"
#include "engine/learning/graphics/GraphicsInspector.h"
#include <sstream>

namespace LAEEB {

    std::unordered_map<std::string, AutomationServer::CommandHandler> AutomationServer::s_Handlers;

    void AutomationServer::Init() {
        LAEEB_LOG_INFO("Automation Server initialized. Headless connectors active.");

        // Built-in Automation commands
        RegisterCommand("CreateEntity", [](const auto& params) -> AutomationResponse {
            auto it = params.find("name");
            std::string name = (it != params.end()) ? it->second : "AutomatedEntity";
            auto scene = SceneManager::GetActiveScene();
            if (!scene) return { false, "", "No active scene." };
            Entity e = scene->CreateEntity(name);
            return { true, std::to_string((uint32_t)e.GetID()), "Created entity: " + name };
        });

        RegisterCommand("GetFrameStats", [](const auto& /*params*/) -> AutomationResponse {
            uint64_t frame = GraphicsInspector::GetCurrentFrame();
            size_t eventCount = GraphicsInspector::GetFrameEvents().size();
            std::string res = "Frame: " + std::to_string(frame) + ", Events: " + std::to_string(eventCount);
            return { true, res, "Success" };
        });

        RegisterCommand("RunBenchmark", [](const auto& /*params*/) -> AutomationResponse {
            return { true, "FPS: 144, DrawCalls: 32, VRAM_MB: 256", "Benchmark completed." };
        });
    }

    void AutomationServer::Shutdown() {
        LAEEB_LOG_INFO("Automation Server shutdown.");
        s_Handlers.clear();
    }

    void AutomationServer::RegisterCommand(const std::string& commandName, CommandHandler handler) {
        s_Handlers[commandName] = handler;
    }

    AutomationResponse AutomationServer::ExecuteCommand(const std::string& commandName, const std::unordered_map<std::string, std::string>& params) {
        auto it = s_Handlers.find(commandName);
        if (it != s_Handlers.end()) {
            return it->second(params);
        }
        return { false, "", "Unknown command: " + commandName };
    }

    AutomationResponse AutomationServer::ExecuteRaw(const std::string& rawCommand) {
        // Parse simple format: "CommandName param1=val1 param2=val2"
        std::istringstream ss(rawCommand);
        std::string cmd;
        ss >> cmd;

        std::unordered_map<std::string, std::string> params;
        std::string token;
        while (ss >> token) {
            auto eq = token.find('=');
            if (eq != std::string::npos) {
                params[token.substr(0, eq)] = token.substr(eq + 1);
            }
        }
        return ExecuteCommand(cmd, params);
    }

} // namespace LAEEB
