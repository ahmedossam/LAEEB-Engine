#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <memory>

namespace LAEEB {

    struct AutomationResponse {
        bool Success = false;
        std::string Result;
        std::string Message;
    };

    class AutomationServer {
    public:
        using CommandHandler = std::function<AutomationResponse(const std::unordered_map<std::string, std::string>&)>;

        static void Init();
        static void Shutdown();

        static void RegisterCommand(const std::string& commandName, CommandHandler handler);
        static AutomationResponse ExecuteCommand(const std::string& commandName, const std::unordered_map<std::string, std::string>& params);

        // Execute serialized command string (e.g. JSON-RPC or key=val pairs)
        static AutomationResponse ExecuteRaw(const std::string& rawCommand);

    private:
        static std::unordered_map<std::string, CommandHandler> s_Handlers;
    };

} // namespace LAEEB
