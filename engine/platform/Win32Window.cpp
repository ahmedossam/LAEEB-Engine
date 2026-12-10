#include "Win32Window.h"

#ifdef _WIN32
#include "engine/core/Log.h"
#include "engine/core/EventBus.h"

#include <windowsx.h>
#include <dwmapi.h>
#include <imgui.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace LAEEB {

    Window* Window::Create(const WindowProps& props) {
        return new Win32Window(props);
    }

    Win32Window::Win32Window(const WindowProps& props) {
        Init(props);
    }

    Win32Window::~Win32Window() {
        Shutdown();
    }

    void Win32Window::Init(const WindowProps& props) {
        m_Data.Title = props.Title;
        m_Data.Width = props.Width;
        m_Data.Height = props.Height;
        m_Data.ShouldClose = &m_ShouldClose;
        m_Instance = GetModuleHandleW(nullptr);

        LAEEB_LOG_INFO("Creating Native Win32 Window: ", props.Title, " (", props.Width, "x", props.Height, ")");

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.style = CS_CLASSDC;
        wc.lpfnWndProc = Win32Window::WindowProc;
        wc.hInstance = m_Instance;
        wc.hIcon = static_cast<HICON>(LoadImageW(nullptr, L"assets/icons/laeeb_icon.ico", IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE));
        if (!wc.hIcon) wc.hIcon = LoadIconW(m_Instance, L"IDI_LAEEB_ICON");
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"LAEEBEngineWindowClass";

        RegisterClassExW(&wc);

        RECT rect{ 0, 0, static_cast<LONG>(props.Width), static_cast<LONG>(props.Height) };
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
        int winW = rect.right - rect.left;
        int winH = rect.bottom - rect.top;
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        int posX = (screenW > winW) ? (screenW - winW) / 2 : 0;
        int posY = (screenH > winH) ? (screenH - winH) / 2 : 0;

        // Proper UTF-8 -> UTF-16 conversion for window title
        int wideLen = MultiByteToWideChar(CP_UTF8, 0, props.Title.c_str(), -1, nullptr, 0);
        std::wstring wideTitle(wideLen > 0 ? static_cast<size_t>(wideLen - 1) : 0, L'\0');
        if (wideLen > 1) {
            MultiByteToWideChar(CP_UTF8, 0, props.Title.c_str(), -1, wideTitle.data(), wideLen);
        }

        m_Hwnd = CreateWindowExW(
            0,
            wc.lpszClassName,
            wideTitle.c_str(),
            WS_OVERLAPPEDWINDOW,
            posX, posY,
            winW,
            winH,
            nullptr,
            nullptr,
            m_Instance,
            &m_Data
        );

        if (!m_Hwnd) {
            LAEEB_LOG_ERROR("Failed to create Win32 Window!");
            m_ShouldClose = true;
            return;
        }

        // Enable Windows 10/11 dark title bar to match the LAEEB Pro Dark editor theme
        BOOL useDarkMode = TRUE;
        constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
        DwmSetWindowAttribute(m_Hwnd, kDwmwaUseImmersiveDarkMode, &useDarkMode, sizeof(useDarkMode));

        ShowWindow(m_Hwnd, SW_SHOWDEFAULT);
        UpdateWindow(m_Hwnd);
    }

    void Win32Window::Shutdown() {
        if (m_Hwnd) {
            DestroyWindow(m_Hwnd);
            m_Hwnd = nullptr;
        }
        if (m_Instance) {
            UnregisterClassW(L"LAEEBEngineWindowClass", m_Instance);
            m_Instance = nullptr;
        }
    }

    void Win32Window::OnUpdate() {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) {
                m_ShouldClose = true;
            }
        }
    }

    LRESULT CALLBACK Win32Window::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
            return TRUE;
        }

        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }

        auto* data = reinterpret_cast<WindowData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

        switch (msg) {
            case WM_SIZE: {
                if (data && wParam != SIZE_MINIMIZED) {
                    uint32_t w = static_cast<uint32_t>(LOWORD(lParam));
                    uint32_t h = static_cast<uint32_t>(HIWORD(lParam));
                    data->Width = w;
                    data->Height = h;
                    EventBus::Publish(WindowResizeEvent(w, h));
                }
                return 0;
            }
            case WM_CLOSE: {
                if (data && data->ShouldClose) {
                    *data->ShouldClose = true;
                }
                EventBus::Publish(WindowCloseEvent());
                PostQuitMessage(0);
                return 0;
            }
            case WM_DESTROY: {
                PostQuitMessage(0);
                return 0;
            }
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: {
                bool isRepeat = (lParam & (1 << 30)) != 0;
                EventBus::Publish(KeyPressedEvent(static_cast<int>(wParam), isRepeat));
                return 0;
            }
            case WM_KEYUP:
            case WM_SYSKEYUP: {
                EventBus::Publish(KeyReleasedEvent(static_cast<int>(wParam)));
                return 0;
            }
            case WM_MOUSEMOVE: {
                float x = static_cast<float>(GET_X_LPARAM(lParam));
                float y = static_cast<float>(GET_Y_LPARAM(lParam));
                EventBus::Publish(MouseMovedEvent(x, y));
                return 0;
            }
            case WM_LBUTTONDOWN:
                EventBus::Publish(MouseButtonEvent(0, true));
                return 0;
            case WM_LBUTTONUP:
                EventBus::Publish(MouseButtonEvent(0, false));
                return 0;
            case WM_RBUTTONDOWN:
                EventBus::Publish(MouseButtonEvent(1, true));
                return 0;
            case WM_RBUTTONUP:
                EventBus::Publish(MouseButtonEvent(1, false));
                return 0;
            case WM_MBUTTONDOWN:
                EventBus::Publish(MouseButtonEvent(2, true));
                return 0;
            case WM_MBUTTONUP:
                EventBus::Publish(MouseButtonEvent(2, false));
                return 0;
            case WM_MOUSEWHEEL: {
                float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                EventBus::Publish(MouseScrollEvent(0.0f, delta));
                return 0;
            }
            default:
                break;
        }

        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

} // namespace LAEEB
#endif
