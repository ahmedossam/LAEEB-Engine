#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <vector>
#include <typeindex>
#include <memory>
#include <cstdint>

namespace LAEEB {

    class Event {
    public:
        virtual ~Event() = default;
        virtual const char* GetName() const = 0;
    };

    class WindowCloseEvent : public Event {
    public:
        const char* GetName() const override { return "WindowCloseEvent"; }
    };

    class WindowResizeEvent : public Event {
    public:
        WindowResizeEvent(uint32_t width, uint32_t height)
            : m_Width(width), m_Height(height) {}

        uint32_t GetWidth() const { return m_Width; }
        uint32_t GetHeight() const { return m_Height; }
        const char* GetName() const override { return "WindowResizeEvent"; }

    private:
        uint32_t m_Width;
        uint32_t m_Height;
    };

    class KeyPressedEvent : public Event {
    public:
        KeyPressedEvent(int keycode, bool isRepeat = false)
            : m_KeyCode(keycode), m_IsRepeat(isRepeat) {}

        int GetKeyCode() const { return m_KeyCode; }
        bool IsRepeat() const { return m_IsRepeat; }
        const char* GetName() const override { return "KeyPressedEvent"; }

    private:
        int m_KeyCode;
        bool m_IsRepeat;
    };

    class KeyReleasedEvent : public Event {
    public:
        KeyReleasedEvent(int keycode) : m_KeyCode(keycode) {}
        int GetKeyCode() const { return m_KeyCode; }
        const char* GetName() const override { return "KeyReleasedEvent"; }

    private:
        int m_KeyCode;
    };

    class MouseMovedEvent : public Event {
    public:
        MouseMovedEvent(float x, float y) : m_MouseX(x), m_MouseY(y) {}
        float GetX() const { return m_MouseX; }
        float GetY() const { return m_MouseY; }
        const char* GetName() const override { return "MouseMovedEvent"; }

    private:
        float m_MouseX;
        float m_MouseY;
    };

    class MouseButtonEvent : public Event {
    public:
        MouseButtonEvent(int button, bool pressed) : m_Button(button), m_Pressed(pressed) {}
        int GetButton() const { return m_Button; }
        bool IsPressed() const { return m_Pressed; }
        const char* GetName() const override { return "MouseButtonEvent"; }

    private:
        int m_Button;
        bool m_Pressed;
    };

    class MouseScrollEvent : public Event {
    public:
        MouseScrollEvent(float xOffset, float yOffset) : m_XOffset(xOffset), m_YOffset(yOffset) {}
        float GetXOffset() const { return m_XOffset; }
        float GetYOffset() const { return m_YOffset; }
        const char* GetName() const override { return "MouseScrollEvent"; }

    private:
        float m_XOffset;
        float m_YOffset;
    };

    class EventBus {
    public:
        using EventCallbackFn = std::function<void(const Event&)>;

        template<typename T>
        static void Subscribe(std::function<void(const T&)> handler) {
            auto wrapper = [handler](const Event& e) {
                handler(static_cast<const T&>(e));
            };
            s_Listeners[typeid(T)].push_back(wrapper);
        }

        template<typename T>
        static void Publish(const T& event) {
            auto it = s_Listeners.find(typeid(T));
            if (it != s_Listeners.end()) {
                for (const auto& listener : it->second) {
                    listener(event);
                }
            }
        }

        static void Clear() {
            s_Listeners.clear();
        }

    private:
        static inline std::unordered_map<std::type_index, std::vector<EventCallbackFn>> s_Listeners;
    };

} // namespace LAEEB
