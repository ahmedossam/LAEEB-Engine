#pragma once

#include "Window.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace LAEEB {

    class Win32Window : public Window {
    public:
        explicit Win32Window(const WindowProps& props);
        ~Win32Window() override;

        void OnUpdate() override;
        uint32_t GetWidth() const override { return m_Data.Width; }
        uint32_t GetHeight() const override { return m_Data.Height; }
        bool ShouldClose() const override { return m_ShouldClose; }
        void* GetNativeWindow() const override { return m_Hwnd; }

        HWND GetHwnd() const { return m_Hwnd; }

    private:
        void Init(const WindowProps& props);
        void Shutdown();

        static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

        HWND m_Hwnd = nullptr;
        HINSTANCE m_Instance = nullptr;
        bool m_ShouldClose = false;

        struct WindowData {
            std::string Title;
            uint32_t Width = 1280;
            uint32_t Height = 720;
            bool* ShouldClose = nullptr;
        };
        WindowData m_Data;
    };

} // namespace LAEEB
#endif
