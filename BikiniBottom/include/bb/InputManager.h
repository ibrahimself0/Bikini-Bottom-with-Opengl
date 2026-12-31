#pragma once

#include <functional>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include <oph/Camera.h>
#include <oph/Controls.h>

struct GLFWwindow;

namespace bb
{
// Unifies GLFW keyboard and mouse input across camera modes.
// In Orbit mode it delegates mouse/keyboard handling to oph::Controls; in
// Free Roam and Driver's Seat modes it installs its own callbacks so mouse
// look and pointer lock can be used without fighting the orbit camera.
class InputManager
{
public:
    using ActionHandler = std::function<void(int key)>;

    InputManager(GLFWwindow* window, oph::Camera& orbitCamera);
    ~InputManager();

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;

    void SetOrbitControlsActive(bool active);
    void SetActionHandler(ActionHandler handler) { actionHandler_ = std::move(handler); }

    bool KeyDown(int key) const;
    bool KeyPressed(int key) const;
    glm::vec2 MouseDelta() const { return mouseDelta_; }
    bool PointerLocked() const;
    void TogglePointerLock();

    void EndFrame();

    // GLFW callbacks (public so free helpers can install them directly).
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorCallback(GLFWwindow* window, double x, double y);

private:
    static InputManager* Find(GLFWwindow* window);

    GLFWwindow* window_ = nullptr;
    oph::Camera& orbitCamera_;
    std::unique_ptr<oph::Controls> orbitControls_;
    ActionHandler actionHandler_;
    std::vector<int> pressedKeys_;
    glm::vec2 mouseDelta_{ 0.0f };
    bool dragging_ = false;
    double lastMouseX_ = 0.0;
    double lastMouseY_ = 0.0;
};
} // namespace bb
