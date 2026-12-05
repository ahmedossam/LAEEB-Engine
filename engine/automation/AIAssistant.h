#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <cstdint>

namespace LAEEB {

enum class AIRole {
    SceneAnalyst = 0,
    StyleDirector,
    ShaderAuthor,
    PerformanceReviewer,
    ExecutionTool
};

struct ParameterMutation {
    std::string TargetSystem; // "StyleProfile", "Shader", "PyroSolver", "Scene"
    std::string ParameterName;
    float       OldValue = 0.0f;
    float       NewValue = 0.0f;
    std::string OldString;
    std::string NewString;
};

enum class ProposalStatus {
    Pending = 0,
    Approved,
    Rejected,
    Reverted
};

struct AIProposal {
    uint32_t               ID = 0;
    AIRole                 Role = AIRole::StyleDirector;
    std::string            RoleTitle;
    std::string            Title;
    std::string            Description;
    std::string            VisualPreview;
    float                  EstimatedMsDelta = 0.0f; // Negative = performance savings
    ProposalStatus         Status = ProposalStatus::Pending;
    std::vector<ParameterMutation> Mutations;
};

class AIAssistant {
public:
    AIAssistant();

    void SubmitUserPrompt(const std::string& prompt);

    const std::vector<AIProposal>& GetProposals() const { return m_Proposals; }
    const std::vector<AIProposal>& GetKnowledgeLog() const { return m_KnowledgeLog; }

    bool ApproveProposal(uint32_t id);
    bool RejectProposal(uint32_t id);
    bool UndoProposal(uint32_t id);

    void SetOnApplyMutation(std::function<void(const ParameterMutation&, bool isUndo)> callback) {
        m_OnApplyMutation = std::move(callback);
    }

private:
    void GenerateProposalForQuery(const std::string& prompt);

    std::vector<AIProposal> m_Proposals;
    std::vector<AIProposal> m_KnowledgeLog;
    uint32_t                m_NextProposalID = 101;

    std::function<void(const ParameterMutation&, bool)> m_OnApplyMutation;
};

} // namespace LAEEB
