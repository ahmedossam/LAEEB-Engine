#pragma once

#include "engine/learning/LearningModule.h"
#include <imgui.h>
#include <functional>

namespace LAEEB::Editor {

class LearningPanel {
public:
    explicit LearningPanel(LearningModule* module);

    void Draw();

    void SetOnApplyLesson(std::function<void(size_t lessonIndex)> callback) {
        m_OnApplyLesson = std::move(callback);
    }

private:
    LearningModule* m_Module = nullptr;
    std::function<void(size_t)> m_OnApplyLesson;
};

} // namespace LAEEB::Editor
