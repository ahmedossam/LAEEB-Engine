#pragma once

#include <chrono>

namespace LAEEB {

    class Time {
    public:
        static void Init();
        static void Update();

        static float GetDeltaTime() { return s_DeltaTime; }
        static float GetTotalTime() { return s_TotalTime; }
        static uint64_t GetFrameCount() { return s_FrameCount; }

    private:
        static inline float s_DeltaTime = 0.0f;
        static inline float s_TotalTime = 0.0f;
        static inline uint64_t s_FrameCount = 0;
        static inline std::chrono::time_point<std::chrono::high_resolution_clock> s_LastFrameTime;
    };

    class Timestep {
    public:
        Timestep(float time = 0.0f) : m_Time(time) {}

        operator float() const { return m_Time; }
        float GetSeconds() const { return m_Time; }
        float GetMilliseconds() const { return m_Time * 1000.0f; }

    private:
        float m_Time;
    };

} // namespace LAEEB
