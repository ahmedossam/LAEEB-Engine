#include "Input.h"
#include <GLFW/glfw3.h>

namespace LAEEB {

    bool Input::IsKeyPressed(int keycode) {
        auto window = glfwGetCurrentContext();
        if (!window) return false;
        int state = glfwGetKey(window, keycode);
        return state == GLFW_PRESS || state == GLFW_REPEAT;
    }

    bool Input::IsMouseButtonPressed(int button) {
        auto window = glfwGetCurrentContext();
        if (!window) return false;
        int state = glfwGetMouseButton(window, button);
        return state == GLFW_PRESS;
    }

    std::pair<float, float> Input::GetMousePosition() {
        auto window = glfwGetCurrentContext();
        if (!window) return { 0.0f, 0.0f };
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        return { (float)xpos, (float)ypos };
    }

    float Input::GetMouseX() {
        return GetMousePosition().first;
    }

    float Input::GetMouseY() {
        return GetMousePosition().second;
    }

} // namespace LAEEB
