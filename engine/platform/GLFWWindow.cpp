#include "GLFWWindow.h"
#include "engine/core/Log.h"
#include "engine/core/EventBus.h"

#include <GLFW/glfw3.h>

namespace LAEEB {

    static bool s_GLFWInitialized = false;

    Window* Window::Create(const WindowProps& props) {
        return new GLFWWindow(props);
    }

    GLFWWindow::GLFWWindow(const WindowProps& props) {
        Init(props);
    }

    GLFWWindow::~GLFWWindow() {
        Shutdown();
    }

    void GLFWWindow::Init(const WindowProps& props) {
        m_Data.Title = props.Title;
        m_Data.Width = props.Width;
        m_Data.Height = props.Height;

        LAEEB_LOG_INFO("Creating GLFW Window: ", props.Title, " (", props.Width, "x", props.Height, ")");

        if (!s_GLFWInitialized) {
            int success = glfwInit();
            if (!success) {
                LAEEB_LOG_ERROR("Could not initialize GLFW!");
                return;
            }
            s_GLFWInitialized = true;
        }

        // Vulkan: do not create an OpenGL context
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        m_Window = glfwCreateWindow((int)props.Width, (int)props.Height, m_Data.Title.c_str(), nullptr, nullptr);
        if (!m_Window) {
            LAEEB_LOG_ERROR("Failed to create GLFW Window!");
            return;
        }

        glfwSetWindowUserPointer(m_Window, &m_Data);

        // GLFW Event Callbacks
        glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height) {
            auto data = (WindowData*)glfwGetWindowUserPointer(window);
            data->Width = width;
            data->Height = height;
            EventBus::Publish(WindowResizeEvent(width, height));
        });

        glfwSetWindowCloseCallback(m_Window, [](GLFWwindow*) {
            EventBus::Publish(WindowCloseEvent());
        });

        glfwSetKeyCallback(m_Window, [](GLFWwindow*, int key, int, int action, int) {
            switch (action) {
                case GLFW_PRESS:
                    EventBus::Publish(KeyPressedEvent(key, false));
                    break;
                case GLFW_RELEASE:
                    EventBus::Publish(KeyReleasedEvent(key));
                    break;
                case GLFW_REPEAT:
                    EventBus::Publish(KeyPressedEvent(key, true));
                    break;
            }
        });

        glfwSetCursorPosCallback(m_Window, [](GLFWwindow*, double xPos, double yPos) {
            EventBus::Publish(MouseMovedEvent((float)xPos, (float)yPos));
        });

        glfwSetMouseButtonCallback(m_Window, [](GLFWwindow*, int button, int action, int /*mods*/) {
            EventBus::Publish(MouseButtonEvent(button, action == GLFW_PRESS || action == GLFW_REPEAT));
        });

        glfwSetScrollCallback(m_Window, [](GLFWwindow*, double xOff, double yOff) {
            EventBus::Publish(MouseScrollEvent((float)xOff, (float)yOff));
        });
    }

    void GLFWWindow::Shutdown() {
        if (m_Window) {
            glfwDestroyWindow(m_Window);
            m_Window = nullptr;
        }
    }

    void GLFWWindow::OnUpdate() {
        glfwPollEvents();
        // Vulkan owns buffer swap via vkQueuePresentKHR — no glfwSwapBuffers here
    }

    bool GLFWWindow::ShouldClose() const {
        return m_Window ? glfwWindowShouldClose(m_Window) : true;
    }

} // namespace LAEEB
