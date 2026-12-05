#pragma once

#include "Window.h"

struct GLFWwindow;

namespace LAEEB {

    class GLFWWindow : public Window {
    public:
        GLFWWindow(const WindowProps& props);
        ~GLFWWindow() override;

        void OnUpdate() override;
        uint32_t GetWidth() const override { return m_Data.Width; }
        uint32_t GetHeight() const override { return m_Data.Height; }
        bool ShouldClose() const override;
        void* GetNativeWindow() const override { return m_Window; }

    private:
        void Init(const WindowProps& props);
        void Shutdown();

        GLFWwindow* m_Window = nullptr;

        struct WindowData {
            std::string Title;
            uint32_t Width, Height;
        };

        WindowData m_Data;
    };

} // namespace LAEEB
