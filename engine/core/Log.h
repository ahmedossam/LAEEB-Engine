#pragma once

#include <string>
#include <iostream>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>

namespace LAEEB {

    enum class LogLevel {
        Trace = 0,
        Info,
        Warn,
        Error,
        Fatal
    };

    struct LogEntry {
        LogLevel Level;
        std::string Prefix;
        std::string Message;
        std::string Timestamp;
    };

    class Log {
    public:
        static void Init();
        static void Shutdown();

        template<typename... Args>
        static void Print(LogLevel level, const std::string& prefix, Args&&... args) {
            std::ostringstream ss;
            (ss << ... << std::forward<Args>(args));
            Output(level, prefix, ss.str());
        }

        static const std::vector<LogEntry>& GetEntries();
        static void Clear();

    private:
        static void Output(LogLevel level, const std::string& prefix, const std::string& message);
    };

} // namespace LAEEB

// Logging Macros
#define LAEEB_LOG_INFO(...)  ::LAEEB::Log::Print(::LAEEB::LogLevel::Info,  "INFO",  __VA_ARGS__)
#define LAEEB_LOG_WARN(...)  ::LAEEB::Log::Print(::LAEEB::LogLevel::Warn,  "WARN",  __VA_ARGS__)
#define LAEEB_LOG_ERROR(...) ::LAEEB::Log::Print(::LAEEB::LogLevel::Error, "ERROR", __VA_ARGS__)
#define LAEEB_LOG_TRACE(...) ::LAEEB::Log::Print(::LAEEB::LogLevel::Trace, "TRACE", __VA_ARGS__)
#define LAEEB_LOG_FATAL(...) ::LAEEB::Log::Print(::LAEEB::LogLevel::Fatal, "FATAL", __VA_ARGS__)
