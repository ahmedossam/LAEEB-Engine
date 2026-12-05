#pragma once

#include <string>

struct GLFWwindow;

namespace engine::platform {

class Window {
public:
    Window(int width, int height, std::string title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] bool shouldClose() const;
    void pollEvents() const;
    [[nodiscard]] GLFWwindow* nativeHandle() const { return handle_; }

private:
    GLFWwindow* handle_ = nullptr;
};

} // namespace engine::platform
