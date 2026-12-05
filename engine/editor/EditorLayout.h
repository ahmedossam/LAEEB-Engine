#pragma once

#include "engine/core/ProjectConfig.h"
#include <imgui.h>
#include <functional>
#include <string>

namespace LAEEB::Editor {

class EditorLayout {
public:
    EditorLayout(ProjectConfig& config);

    void BeginDockSpace();
    void DrawMenuBar(
        const std::function<void()>& onNewScene,
        const std::function<void()>& onOpenScene,
        const std::function<void()>& onSaveScene,
        const std::function<void()>& onSaveSceneAs,
        const std::function<void()>& onExit
    );
    void EndDockSpace();

    void DrawAboutModal();

private:
    ProjectConfig& m_Config;
    bool           m_ShowAboutModal = false;
};

} // namespace LAEEB::Editor
