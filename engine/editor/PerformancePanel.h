#pragma once

#include <imgui.h>
#include <vector>
#include <cstdint>

namespace LAEEB {
    class OrbitCamera;
}

namespace LAEEB::Editor {

class PerformancePanel {
public:
    PerformancePanel();
    void Draw(const OrbitCamera* camera, uint32_t viewportWidth, uint32_t viewportHeight);

private:
    std::vector<float> m_FrameTimeHistory;
    size_t             m_MaxHistorySamples = 120;
    float              m_TimeSinceLastUpdate = 0.0f;
};

} // namespace LAEEB::Editor
