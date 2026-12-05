#pragma once

#include "engine/renderer/StyleProfile.h"
#include <imgui.h>
#include <functional>

namespace LAEEB::Editor {

class StyleProfilePanel {
public:
    explicit StyleProfilePanel(StyleProfileManager* manager);

    void Draw();

    void SetOnStyleChanged(std::function<void(const StyleProfile&)> callback) {
        m_OnStyleChanged = std::move(callback);
    }

private:
    StyleProfileManager* m_Manager = nullptr;
    std::function<void(const StyleProfile&)> m_OnStyleChanged;
    char m_NewProfileName[64] = "MyStyle";
};

} // namespace LAEEB::Editor
