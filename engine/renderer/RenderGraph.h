#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <chrono>

namespace LAEEB {

enum class PassType {
    Raster,
    Compute,
    Transfer
};

struct RenderGraphPass {
    std::string              Name;
    PassType                 Type = PassType::Raster;
    std::string              Description;
    std::string              ShaderName;
    std::vector<std::string> Inputs;
    std::vector<std::string> Outputs;
    bool                     Enabled = true;
    float                    ExecutionTimeMs = 0.0f;

    std::function<void()> ExecuteFn;
};

class RenderGraph {
public:
    RenderGraph();
    ~RenderGraph() = default;

    void AddPass(RenderGraphPass pass);
    void ClearPasses();

    void Execute();

    std::vector<RenderGraphPass>& GetPasses() { return m_Passes; }
    const std::vector<RenderGraphPass>& GetPasses() const { return m_Passes; }

    RenderGraphPass* FindPass(const std::string& name);
    void SetPassEnabled(const std::string& name, bool enabled);

    float GetTotalGpuTimeMs() const;

    /// Populate standard LAEEB Engine graphics pipeline passes
    void SetupDefaultPipeline();

private:
    std::vector<RenderGraphPass> m_Passes;
};

} // namespace LAEEB
