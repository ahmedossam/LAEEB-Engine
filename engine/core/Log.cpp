#include "Log.h"

#include <vector>
#include <mutex>

namespace LAEEB {

    static std::vector<LogEntry> s_Entries;
    static std::mutex s_LogMutex;

    void Log::Init() {
        std::cout << "[LAEEB Engine] Logger Initialized." << std::endl;
    }

    void Log::Shutdown() {
        std::cout << "[LAEEB Engine] Logger Shutdown." << std::endl;
    }

    const std::vector<LogEntry>& Log::GetEntries() {
        std::lock_guard<std::mutex> lock(s_LogMutex);
        return s_Entries;
    }

    void Log::Clear() {
        std::lock_guard<std::mutex> lock(s_LogMutex);
        s_Entries.clear();
    }

    void Log::Output(LogLevel level, const std::string& prefix, const std::string& message) {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::tm buf{};
#if defined(_WIN32)
        localtime_s(&buf, &in_time_t);
#else
        localtime_r(&in_time_t, &buf);
#endif
        std::ostringstream timeSs;
        timeSs << std::put_time(&buf, "%H:%M:%S");
        std::string timeStr = timeSs.str();

        std::cout << "[" << timeStr << "] [" << prefix << "] " << message << std::endl;

        std::lock_guard<std::mutex> lock(s_LogMutex);
        if (s_Entries.size() > 1000) {
            s_Entries.erase(s_Entries.begin(), s_Entries.begin() + 100);
        }
        s_Entries.push_back({ level, prefix, message, timeStr });
    }

} // namespace LAEEB
