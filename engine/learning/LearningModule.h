#pragma once

#include <string>
#include <vector>
#include <functional>

namespace LAEEB {

struct LessonCard {
    std::string Title;
    std::string Category;
    std::string Summary;

    // The 4 synchronized explanation layers
    std::string PhysicalIntuition;
    std::string MathFormulation;
    std::string CodeImplementation;
    std::string GpuPerfImpact;

    std::function<void()> ApplyScenario;
};

class LearningModule {
public:
    LearningModule();

    const std::vector<LessonCard>& GetLessons() const { return m_Lessons; }
    size_t GetActiveLessonIndex() const { return m_ActiveLessonIndex; }
    void SetActiveLessonIndex(size_t index) {
        if (index < m_Lessons.size()) m_ActiveLessonIndex = index;
    }
    const LessonCard& GetActiveLesson() const { return m_Lessons[m_ActiveLessonIndex]; }

    void RegisterLesson(LessonCard lesson);

private:
    void InitStandardCurriculum();

    std::vector<LessonCard> m_Lessons;
    size_t                  m_ActiveLessonIndex = 0;
};

} // namespace LAEEB
