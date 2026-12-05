#include "AIAssistantPanel.h"
#include <cstdio>

namespace LAEEB::Editor {

AIAssistantPanel::AIAssistantPanel(AIAssistant* assistant)
    : m_Assistant(assistant)
{
}

void AIAssistantPanel::Draw()
{
    if (!m_Assistant) return;

    ImGui::SetNextWindowSize(ImVec2(500, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("AI Technical-Art Assistant")) {
        ImGui::End();
        return;
    }

    ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "LAEEB AI Co-Pilot (Supervised Multi-Role Advisory)");
    ImGui::TextDisabled("Proposals are non-destructive and require explicit user approval.");
    ImGui::Separator();

    // Quick Action Chips / Shortcuts
    ImGui::Text("Quick Prompts:");
    ImGui::SameLine();
    if (ImGui::SmallButton("Anime Cel-Look")) {
        m_Assistant->SubmitUserPrompt("Make this look like an anime cel-shaded scene");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Fire Explosion")) {
        m_Assistant->SubmitUserPrompt("Inject high buoyancy fiery explosion into pyro volume");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Perf Boost")) {
        m_Assistant->SubmitUserPrompt("Optimize current style and rendering for high frame rates");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Retro Pixel")) {
        m_Assistant->SubmitUserPrompt("Convert visual style into retro low-res pixel art");
    }

    ImGui::Spacing();

    // Input Box
    ImGui::PushItemWidth(-70);
    bool enterPressed = ImGui::InputTextWithHint("##AIPrompt", "Ask for styling, cloud physics, shader changes, or optimization...", m_PromptInput, sizeof(m_PromptInput), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if ((ImGui::Button("Submit") || enterPressed) && m_PromptInput[0] != '\0') {
        m_Assistant->SubmitUserPrompt(m_PromptInput);
        m_PromptInput[0] = '\0';
    }

    ImGui::Separator();

    // Proposal Feed
    ImGui::BeginChild("ProposalFeed", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

    const auto& proposals = m_Assistant->GetProposals();
    if (proposals.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled("No active proposals. Ask a question or click a quick prompt above to begin!");
    } else {
        for (int i = static_cast<int>(proposals.size()) - 1; i >= 0; --i) {
            RenderProposalCard(proposals[i]);
            ImGui::Spacing();
        }
    }

    ImGui::EndChild();
    ImGui::End();
}

void AIAssistantPanel::RenderProposalCard(const AIProposal& prop)
{
    ImGui::PushID(static_cast<int>(prop.ID));

    // Role Color Banner
    ImVec4 roleColor(0.8f, 0.8f, 0.8f, 1.0f);
    switch (prop.Role) {
        case AIRole::SceneAnalyst:       roleColor = ImVec4(0.2f, 0.7f, 1.0f, 1.0f); break; // Cyan/Blue
        case AIRole::StyleDirector:      roleColor = ImVec4(1.0f, 0.4f, 0.7f, 1.0f); break; // Pink/Magenta
        case AIRole::ShaderAuthor:       roleColor = ImVec4(0.9f, 0.6f, 0.1f, 1.0f); break; // Orange
        case AIRole::PerformanceReviewer:roleColor = ImVec4(0.3f, 0.9f, 0.4f, 1.0f); break; // Green
        case AIRole::ExecutionTool:      roleColor = ImVec4(0.8f, 0.4f, 1.0f, 1.0f); break; // Purple
    }

    ImGui::BeginGroup();
    ImGui::TextColored(roleColor, "[%s]", prop.RoleTitle.c_str());
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", prop.Title.c_str());

    // Performance Delta tag
    ImGui::SameLine();
    if (prop.EstimatedMsDelta < -0.01f) {
        ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.4f, 1.0f), "(%.2f ms Perf Boost)", prop.EstimatedMsDelta);
    } else if (prop.EstimatedMsDelta > 0.01f) {
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.2f, 1.0f), "(+%.2f ms Cost)", prop.EstimatedMsDelta);
    } else {
        ImGui::TextDisabled("(Neutral Perf)");
    }

    ImGui::TextWrapped("%s", prop.Description.c_str());

    if (!prop.VisualPreview.empty()) {
        ImGui::TextColored(ImVec4(0.6f, 0.7f, 0.9f, 1.0f), "Impact: %s", prop.VisualPreview.c_str());
    }

    // Mutations List
    if (!prop.Mutations.empty()) {
        if (ImGui::TreeNodeEx("Parameters Changed", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::BeginTable("MutationsTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("System", ImGuiTableColumnFlags_WidthFixed, 90.0f);
                ImGui::TableSetupColumn("Parameter", ImGuiTableColumnFlags_WidthFixed, 140.0f);
                ImGui::TableSetupColumn("Transition", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();

                for (const auto& m : prop.Mutations) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(m.TargetSystem.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(m.ParameterName.c_str());

                    ImGui::TableSetColumnIndex(2);
                    if (!m.OldString.empty() || !m.NewString.empty()) {
                        ImGui::TextDisabled("%s", m.OldString.c_str());
                        ImGui::SameLine();
                        ImGui::Text("->");
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "%s", m.NewString.c_str());
                    } else {
                        ImGui::TextDisabled("%.2f", m.OldValue);
                        ImGui::SameLine();
                        ImGui::Text("->");
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "%.2f", m.NewValue);
                    }
                }
                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
    }

    // Status & Approval Controls
    ImGui::Spacing();
    switch (prop.Status) {
        case ProposalStatus::Pending:
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.6f, 0.25f, 1.0f));
            if (ImGui::Button("Approve & Apply")) {
                m_Assistant->ApproveProposal(prop.ID);
            }
            ImGui::PopStyleColor();

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
            if (ImGui::Button("Reject")) {
                m_Assistant->RejectProposal(prop.ID);
            }
            ImGui::PopStyleColor();
            break;

        case ProposalStatus::Approved:
            ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.4f, 1.0f), "Status: Approved & Applied");
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.5f, 0.1f, 1.0f));
            if (ImGui::Button("Undo / Revert")) {
                m_Assistant->UndoProposal(prop.ID);
            }
            ImGui::PopStyleColor();
            break;

        case ProposalStatus::Rejected:
            ImGui::TextColored(ImVec4(0.9f, 0.3f, 0.3f, 1.0f), "Status: Rejected");
            break;

        case ProposalStatus::Reverted:
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Status: Reverted");
            ImGui::SameLine();
            if (ImGui::Button("Re-apply")) {
                m_Assistant->ApproveProposal(prop.ID);
            }
            break;
    }

    ImGui::EndGroup();
    ImGui::Separator();
    ImGui::PopID();
}

} // namespace LAEEB::Editor
