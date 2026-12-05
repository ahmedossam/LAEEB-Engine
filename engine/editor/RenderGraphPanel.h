#pragma once

#include "engine/renderer/RenderGraph.h"
#include <imgui.h>
#include <string>

namespace LAEEB::Editor {

class RenderGraphPanel {
public:
    explicit RenderGraphPanel(RenderGraph* graph);
    void Draw();

private:
    RenderGraph* m_Graph = nullptr;
    int          m_SelectedPassIndex = 1; // Default to Opaque Geometry Pass
};

} // namespace LAEEB::Editor
