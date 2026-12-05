#include "LAEEBTime.h"

namespace LAEEB {

    void Time::Init() {
        s_LastFrameTime = std::chrono::high_resolution_clock::now();
        s_DeltaTime = 0.0f;
        s_TotalTime = 0.0f;
        s_FrameCount = 0;
    }

    void Time::Update() {
        auto currentFrameTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> elapsed = currentFrameTime - s_LastFrameTime;
        s_DeltaTime = elapsed.count();
        s_LastFrameTime = currentFrameTime;
        s_TotalTime += s_DeltaTime;
        s_FrameCount++;
    }

} // namespace LAEEB
