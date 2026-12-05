#include "Window.hpp"

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <utility>

namespace engine::platform {

Window::Window(int width, int height, std::string title) {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    handle_ = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!handle_) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }
}

Window::~Window() {
    if (handle_) {
        glfwDestroyWindow(handle_);
        glfwTerminate();
    }
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(handle_) != 0;
}

void Window::pollEvents() const {
    glfwPollEvents();
}

} // namespace engine::platform
