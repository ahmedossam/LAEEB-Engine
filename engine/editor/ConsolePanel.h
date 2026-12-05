#pragma once

#include "engine/core/Log.h"
#include <imgui.h>
#include <string>

namespace LAEEB::Editor {

class ConsolePanel {
public:
    ConsolePanel() = default;
    void Draw();

private:
    bool m_AutoScroll = true;
    bool m_ShowInfo   = true;
    bool m_ShowWarn   = true;
    bool m_ShowError  = true;
    char m_FilterBuffer[256] = "";
};

} // namespace LAEEB::Editor
