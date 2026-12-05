#include "AIAssistant.h"
#include "engine/core/Log.h"
#include <algorithm>

namespace LAEEB {

AIAssistant::AIAssistant() {
    // Generate initial welcome proposal demonstrating the approval workflow
    AIProposal p;
    p.ID = m_NextProposalID++;
    p.Role = AIRole::StyleDirector;
    p.RoleTitle = "Style Director";
    p.Title = "Adopt Hand-Painted Japanese Ink Wash Style";
    p.Description = "Transform the scene into high-contrast Sumi-e ink wash with charcoal density and parchment tones.";
    p.VisualPreview = "2-band density ramp, deep indigo/black shadows, 3.5px rough outline, and zero continuous gradients.";
    p.EstimatedMsDelta = -1.2f; // ~1.2ms faster due to eliminated PBR specular
    p.Status = ProposalStatus::Pending;

    p.Mutations.push_back({ "StyleProfile", "BandingSteps", 1.0f, 2.0f });
    p.Mutations.push_back({ "StyleProfile", "OutlineWidth", 0.0f, 3.5f });
    p.Mutations.push_back({ "StyleProfile", "DensityScale", 1.0f, 3.8f });
    p.Mutations.push_back({ "StyleProfile", "Saturation", 1.0f, 0.15f });

    m_Proposals.push_back(p);
}

void AIAssistant::SubmitUserPrompt(const std::string& prompt) {
    if (prompt.empty()) return;

    LAEEB_LOG_INFO("AIAssistant: Processing user prompt: '", prompt, "'");
    GenerateProposalForQuery(prompt);
}

void AIAssistant::GenerateProposalForQuery(const std::string& prompt) {
    AIProposal p;
    p.ID = m_NextProposalID++;

    std::string lower = prompt;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (lower.find("ink") != std::string::npos || lower.find("hand-painted") != std::string::npos) {
        p.Role = AIRole::StyleDirector;
        p.RoleTitle = "Style Director & Shader Author";
        p.Title = "Stylized Ink Cloud & Charcoal Contours";
        p.Description = "Reduce ray-march steps, apply 2-band density ramp, enable 3.5px silhouette contour, and tone saturation down to charcoal wash.";
        p.VisualPreview = "Blue-black ink wash palette with edge dither and parchment paper tone.";
        p.EstimatedMsDelta = -2.3f; // Estimated 2.3ms savings

        p.Mutations.push_back({ "StyleProfile", "BandingSteps", 1.0f, 2.0f });
        p.Mutations.push_back({ "StyleProfile", "OutlineWidth", 0.0f, 3.5f });
        p.Mutations.push_back({ "StyleProfile", "DensityScale", 1.0f, 3.8f });
        p.Mutations.push_back({ "StyleProfile", "DitherStrength", 0.0f, 0.35f });
        p.Mutations.push_back({ "StyleProfile", "Saturation", 1.0f, 0.20f });
        p.Mutations.push_back({ "PyroSolver", "RaySteps", 128.0f, 64.0f });
    }
    else if (lower.find("fps") != std::string::npos || lower.find("optimize") != std::string::npos || lower.find("perf") != std::string::npos) {
        p.Role = AIRole::PerformanceReviewer;
        p.RoleTitle = "Performance Reviewer";
        p.Title = "Performance Optimization Budget (Target +25 FPS)";
        p.Description = "Halve raymarching steps for volumetric fog, quantize light evaluation, and optimize solver advection sub-steps.";
        p.VisualPreview = "Visual fidelity maintained via temporal filtering while saving 3.8 ms of GPU frame time.";
        p.EstimatedMsDelta = -3.8f;

        p.Mutations.push_back({ "PyroSolver", "RaySteps", 128.0f, 64.0f });
        p.Mutations.push_back({ "StyleProfile", "Roughness", 0.5f, 0.8f });
        p.Mutations.push_back({ "StyleProfile", "BandingSteps", 1.0f, 3.0f });
    }
    else if (lower.find("cel") != std::string::npos || lower.find("anime") != std::string::npos || lower.find("toon") != std::string::npos) {
        p.Role = AIRole::StyleDirector;
        p.RoleTitle = "Style Director";
        p.Title = "Anime Cel Shading & Vibrant Tonal Ramps";
        p.Description = "Enforce 3 discrete shading bands, boost saturation, apply 2.5px ink outline, and soften specular highlights.";
        p.VisualPreview = "Crisp anime aesthetic reminiscent of feature animated films.";
        p.EstimatedMsDelta = -0.4f;

        p.Mutations.push_back({ "StyleProfile", "BandingSteps", 1.0f, 3.0f });
        p.Mutations.push_back({ "StyleProfile", "OutlineWidth", 0.0f, 2.5f });
        p.Mutations.push_back({ "StyleProfile", "Saturation", 1.0f, 1.4f });
        p.Mutations.push_back({ "StyleProfile", "Contrast", 1.0f, 1.25f });
        p.Mutations.push_back({ "StyleProfile", "LightIntensity", 2.0f, 2.8f });
    }
    else {
        p.Role = AIRole::SceneAnalyst;
        p.RoleTitle = "Scene Analyst";
        p.Title = "Artistic Atmosphere Harmonization";
        p.Description = "Calibrate ambient light contrast, increase key light intensity, and balance specular roughness for clear volumetric depth.";
        p.VisualPreview = "Balanced lighting across opaque primitives and atmospheric medium.";
        p.EstimatedMsDelta = -0.1f;

        p.Mutations.push_back({ "StyleProfile", "LightIntensity", 2.0f, 2.6f });
        p.Mutations.push_back({ "StyleProfile", "Contrast", 1.0f, 1.15f });
    }

    m_Proposals.insert(m_Proposals.begin(), p);
    LAEEB_LOG_INFO("AIAssistant: Generated proposal [", p.ID, "] - '", p.Title, "'");
}

bool AIAssistant::ApproveProposal(uint32_t id) {
    for (auto& p : m_Proposals) {
        if (p.ID == id) {
            p.Status = ProposalStatus::Approved;

            if (m_OnApplyMutation) {
                for (const auto& mut : p.Mutations) {
                    m_OnApplyMutation(mut, false);
                }
            }

            m_KnowledgeLog.push_back(p);
            LAEEB_LOG_INFO("AIAssistant: Proposal [", id, "] approved and applied to live scene.");
            return true;
        }
    }
    return false;
}

bool AIAssistant::RejectProposal(uint32_t id) {
    for (auto& p : m_Proposals) {
        if (p.ID == id) {
            p.Status = ProposalStatus::Rejected;
            LAEEB_LOG_INFO("AIAssistant: Proposal [", id, "] rejected.");
            return true;
        }
    }
    return false;
}

bool AIAssistant::UndoProposal(uint32_t id) {
    for (auto& p : m_Proposals) {
        if (p.ID == id && p.Status == ProposalStatus::Approved) {
            p.Status = ProposalStatus::Reverted;

            if (m_OnApplyMutation) {
                for (const auto& mut : p.Mutations) {
                    m_OnApplyMutation(mut, true); // Undo = true
                }
            }

            LAEEB_LOG_INFO("AIAssistant: Proposal [", id, "] reverted. Scene restored.");
            return true;
        }
    }
    return false;
}

} // namespace LAEEB
