#include <oph/Controls.h>

#include <oph/Camera.h>

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace oph
{
namespace
{
// A window -> Controls lookup avoids hijacking glfwSetWindowUserPointer,
// which the application may already be using for its own state.
std::unordered_map<GLFWwindow*, Controls*>& Registry()
{
    static std::unordered_map<GLFWwindow*, Controls*> registry;
    return registry;
}

Controls* Find(GLFWwindow* window)
{
    const auto it = Registry().find(window);
    return it == Registry().end() ? nullptr : it->second;
}
} // namespace

Controls::Controls(GLFWwindow* window, Camera& camera)
    : window_(window), camera_(&camera)
{
    if (window_ == nullptr)
    {
        throw std::invalid_argument("Controls: window must not be null");
    }

    Registry()[window_] = this;

    glfwSetKeyCallback(window_, KeyCallback);
    glfwSetMouseButtonCallback(window_, MouseButtonCallback);
    glfwSetCursorPosCallback(window_, CursorCallback);
    glfwSetScrollCallback(window_, ScrollCallback);
}

Controls::~Controls()
{
    const auto it = Registry().find(window_);
    if (it != Registry().end() && it->second == this)
    {
        Registry().erase(it);
        glfwSetKeyCallback(window_, nullptr);
        glfwSetMouseButtonCallback(window_, nullptr);
        glfwSetCursorPosCallback(window_, nullptr);
        glfwSetScrollCallback(window_, nullptr);
    }
}

void Controls::SetKeyHandler(KeyHandler handler)
{
    keyHandler_ = std::move(handler);
}

void Controls::KeyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int mods)
{
    Controls* controls = Find(window);
    if (controls == nullptr || !controls->enabled_)
    {
        return;
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS && controls->closeOnEscape_)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (controls->keyHandler_)
    {
        controls->keyHandler_(key, action, mods);
    }
}

void Controls::MouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/)
{
    Controls* controls = Find(window);
    if (controls == nullptr || !controls->enabled_)
    {
        return;
    }

    if (action == GLFW_PRESS)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT)
        {
            controls->leftDragging_ = true;
            glfwGetCursorPos(window, &controls->lastMouseX_, &controls->lastMouseY_);
        }
        else if (button == GLFW_MOUSE_BUTTON_RIGHT)
        {
            controls->rightDragging_ = true;
            glfwGetCursorPos(window, &controls->lastMouseX_, &controls->lastMouseY_);
        }
    }
    else if (action == GLFW_RELEASE)
    {
        if (button == GLFW_MOUSE_BUTTON_LEFT)
        {
            controls->leftDragging_ = false;
        }
        else if (button == GLFW_MOUSE_BUTTON_RIGHT)
        {
            controls->rightDragging_ = false;
        }
    }
}

void Controls::CursorCallback(GLFWwindow* window, double x, double y)
{
    Controls* controls = Find(window);
    if (controls == nullptr || !controls->enabled_)
    {
        return;
    }
    if (!controls->leftDragging_ && !controls->rightDragging_)
    {
        return;
    }

    const float dx = static_cast<float>(x - controls->lastMouseX_);
    const float dy = static_cast<float>(y - controls->lastMouseY_);
    controls->lastMouseX_ = x;
    controls->lastMouseY_ = y;

    if (controls->leftDragging_)
    {
        controls->camera_->Orbit(dx * controls->orbitSensitivity_,
                                 -dy * controls->orbitSensitivity_);
    }
    else if (controls->rightDragging_)
    {
        controls->camera_->Pan(-dx * controls->panSensitivity_,
                               dy * controls->panSensitivity_);
    }
}

void Controls::ScrollCallback(GLFWwindow* window, double /*xOffset*/, double yOffset)
{
    Controls* controls = Find(window);
    if (controls == nullptr || !controls->enabled_)
    {
        return;
    }

    controls->camera_->Zoom(static_cast<float>(-yOffset) * controls->zoomSensitivity_);
}

void Controls::Update(float deltaTime)
{
    if (!enabled_ || deltaTime <= 0.0f)
    {
        return;
    }

    const float speed = panSpeed_ * deltaTime;
    float horizontal = 0.0f;
    float vertical = 0.0f;

    if (glfwGetKey(window_, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        horizontal -= speed;
    }
    if (glfwGetKey(window_, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        horizontal += speed;
    }
    if (glfwGetKey(window_, GLFW_KEY_UP) == GLFW_PRESS)
    {
        vertical += speed;
    }
    if (glfwGetKey(window_, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        vertical -= speed;
    }

    if (horizontal != 0.0f || vertical != 0.0f)
    {
        camera_->Pan(horizontal, vertical);
    }
}
} // namespace oph
