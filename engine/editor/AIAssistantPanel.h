#pragma once

#include "engine/automation/AIAssistant.h"
#include <imgui.h>

namespace LAEEB::Editor {

class AIAssistantPanel {
public:
    explicit AIAssistantPanel(AIAssistant* assistant);

    void Draw();

private:
    void RenderProposalCard(const AIProposal& prop);

    AIAssistant* m_Assistant = nullptr;
    char m_PromptInput[512] = "";
    bool m_AutoScroll = true;
};

} // namespace LAEEB::Editor
