#pragma once

#include <utility>

namespace LAEEB {

    class Input {
    public:
        // Polling input states (to be implemented per-platform, e.g., GLFW)
        static bool IsKeyPressed(int keycode);
        static bool IsMouseButtonPressed(int button);
        static std::pair<float, float> GetMousePosition();
        static float GetMouseX();
        static float GetMouseY();
    };

} // namespace LAEEB
