#include "ConsolePanel.h"
#include <cstring>
#include <algorithm>

namespace LAEEB::Editor {

void ConsolePanel::Draw() {
    ImGui::Begin("Console");

    // Toolbar
    if (ImGui::Button("Clear")) {
        Log::Clear();
    }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &m_AutoScroll);
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    ImGui::Checkbox("Info", &m_ShowInfo);
    ImGui::SameLine();
    ImGui::Checkbox("Warn", &m_ShowWarn);
    ImGui::SameLine();
    ImGui::Checkbox("Error", &m_ShowError);

    ImGui::SameLine();
    ImGui::PushItemWidth(200);
    ImGui::InputTextWithHint("##Filter", "Filter...", m_FilterBuffer, sizeof(m_FilterBuffer));
    ImGui::PopItemWidth();

    ImGui::Separator();

    // Log messages child region
    ImGui::BeginChild("LogRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

    const auto& entries = Log::GetEntries();
    std::string filterStr = m_FilterBuffer;
    std::transform(filterStr.begin(), filterStr.end(), filterStr.begin(), ::tolower);

    for (const auto& entry : entries) {
        if (entry.Level == LogLevel::Info && !m_ShowInfo) continue;
        if (entry.Level == LogLevel::Warn && !m_ShowWarn) continue;
        if ((entry.Level == LogLevel::Error || entry.Level == LogLevel::Fatal) && !m_ShowError) continue;

        if (!filterStr.empty()) {
            std::string lowerMsg = entry.Message;
            std::transform(lowerMsg.begin(), lowerMsg.end(), lowerMsg.begin(), ::tolower);
            if (lowerMsg.find(filterStr) == std::string::npos) continue;
        }

        ImVec4 color{ 0.85f, 0.85f, 0.85f, 1.0f };
        if (entry.Level == LogLevel::Info) {
            color = ImVec4{ 0.35f, 0.85f, 0.45f, 1.0f }; // Soft green
        } else if (entry.Level == LogLevel::Warn) {
            color = ImVec4{ 1.0f, 0.8f, 0.2f, 1.0f };   // Warm yellow
        } else if (entry.Level == LogLevel::Error || entry.Level == LogLevel::Fatal) {
            color = ImVec4{ 1.0f, 0.3f, 0.3f, 1.0f };   // Red
        }

        ImGui::TextDisabled("[%s]", entry.Timestamp.c_str());
        ImGui::SameLine();
        ImGui::TextColored(color, "[%s]", entry.Prefix.c_str());
        ImGui::SameLine();
        ImGui::TextUnformatted(entry.Message.c_str());
    }

    if (m_AutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);

    ImGui::EndChild();
    ImGui::End();
}

} // namespace LAEEB::Editor
