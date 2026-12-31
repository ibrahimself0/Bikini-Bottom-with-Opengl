#include <bb/InputManager.h>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace bb
{
namespace
{
std::unordered_map<GLFWwindow*, InputManager*>& Registry()
{
    static std::unordered_map<GLFWwindow*, InputManager*> registry;
    return registry;
}

void InstallOwnCallbacks(GLFWwindow* window)
{
    glfwSetKeyCallback(window, &InputManager::KeyCallback);
    glfwSetMouseButtonCallback(window, &InputManager::MouseButtonCallback);
    glfwSetCursorPosCallback(window, &InputManager::CursorCallback);
    glfwSetScrollCallback(window, nullptr);
}

void ClearCallbacks(GLFWwindow* window)
{
    glfwSetKeyCallback(window, nullptr);
    glfwSetMouseButtonCallback(window, nullptr);
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetScrollCallback(window, nullptr);
}
} // namespace

InputManager::InputManager(GLFWwindow* window, oph::Camera& orbitCamera)
    : window_(window), orbitCamera_(orbitCamera)
{
    if (window == nullptr)
    {
        throw std::invalid_argument("InputManager: window must not be null");
    }
    Registry()[window_] = this;
    SetOrbitControlsActive(false);
}

InputManager::~InputManager()
{
    orbitControls_.reset(); // oph::Controls clears the GLFW callbacks
    ClearCallbacks(window_);
    Registry().erase(window_);
}

void InputManager::SetOrbitControlsActive(bool active)
{
    if (active)
    {
        if (orbitControls_)
        {
            return;
        }
        ClearCallbacks(window_);
        orbitControls_ = std::make_unique<oph::Controls>(window_, orbitCamera_);
        orbitControls_->SetCloseOnEscape(false);
        orbitControls_->SetKeyHandler([this](int key, int action, int /*mods*/)
        {
            if (action == GLFW_PRESS)
            {
                pressedKeys_.push_back(key);
                if (key == GLFW_KEY_ESCAPE && !PointerLocked())
                {
                    glfwSetWindowShouldClose(window_, GLFW_TRUE);
                }
                if (actionHandler_)
                {
                    actionHandler_(key);
                }
            }
        });
        dragging_ = false;
    }
    else
    {
        if (!orbitControls_)
        {
            return;
        }
        orbitControls_.reset(); // clears its callbacks
        InstallOwnCallbacks(window_);
    }
}

InputManager* InputManager::Find(GLFWwindow* window)
{
    const auto it = Registry().find(window);
    return it == Registry().end() ? nullptr : it->second;
}

void InputManager::KeyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    InputManager* input = Find(window);
    if (input == nullptr || action != GLFW_PRESS)
    {
        return;
    }
    input->pressedKeys_.push_back(key);
    if (key == GLFW_KEY_ESCAPE && !input->PointerLocked())
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (input->actionHandler_)
    {
        input->actionHandler_(key);
    }
}

void InputManager::MouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/)
{
    InputManager* input = Find(window);
    if (input == nullptr)
    {
        return;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        input->dragging_ = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &input->lastMouseX_, &input->lastMouseY_);
    }
}

void InputManager::CursorCallback(GLFWwindow* window, double x, double y)
{
    InputManager* input = Find(window);
    if (input == nullptr || (!input->PointerLocked() && !input->dragging_))
    {
        return;
    }
    input->mouseDelta_.x += static_cast<float>(x - input->lastMouseX_);
    input->mouseDelta_.y += static_cast<float>(y - input->lastMouseY_);
    input->lastMouseX_ = x;
    input->lastMouseY_ = y;
}

bool InputManager::KeyDown(int key) const
{
    return glfwGetKey(window_, key) == GLFW_PRESS;
}

bool InputManager::KeyPressed(int key) const
{
    return std::find(pressedKeys_.begin(), pressedKeys_.end(), key) != pressedKeys_.end();
}

bool InputManager::PointerLocked() const
{
    return glfwGetInputMode(window_, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
}

void InputManager::TogglePointerLock()
{
    const bool lock = !PointerLocked();
    glfwSetInputMode(window_, GLFW_CURSOR, lock ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (lock)
    {
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(window_, &x, &y);
        lastMouseX_ = x;
        lastMouseY_ = y;
    }
}

void InputManager::EndFrame()
{
    pressedKeys_.clear();
    mouseDelta_ = { 0.0f, 0.0f };
}
} // namespace bb
