#include "Input.h"

#ifdef _WIN32
#include "engine/core/Application.h"
#include "Window.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace LAEEB {

    bool Input::IsKeyPressed(int keycode) {
        return (GetAsyncKeyState(keycode) & 0x8000) != 0;
    }

    bool Input::IsMouseButtonPressed(int button) {
        int vk = VK_LBUTTON;
        if (button == 1) vk = VK_RBUTTON;
        else if (button == 2) vk = VK_MBUTTON;
        return (GetAsyncKeyState(vk) & 0x8000) != 0;
    }

    std::pair<float, float> Input::GetMousePosition() {
        POINT pt{};
        GetCursorPos(&pt);
        HWND hwnd = static_cast<HWND>(Application::Get().GetWindow().GetNativeWindow());
        if (hwnd) {
            ScreenToClient(hwnd, &pt);
        }
        return { static_cast<float>(pt.x), static_cast<float>(pt.y) };
    }

    float Input::GetMouseX() {
        return GetMousePosition().first;
    }

    float Input::GetMouseY() {
        return GetMousePosition().second;
    }

} // namespace LAEEB
#endif
