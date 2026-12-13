#pragma once

#include <functional>

struct GLFWwindow;

namespace oph
{
class Camera;

// Glue between GLFW input and a Camera.
//
// Built-in behaviour:
//   * left drag    -> orbit
//   * right drag   -> pan
//   * scroll       -> zoom
//   * arrow keys   -> pan (polled every Update)
//   * Esc          -> close the window (can be disabled)
//
// Application-specific keys are delivered through SetKeyHandler().
// Controls does NOT use glfwSetWindowUserPointer, so your own user pointer
// stays available.
//
//     Controls controls(window, camera);
//     controls.SetKeyHandler([&](int key, int action, int) {
//         if (action == GLFW_PRESS && key == GLFW_KEY_SPACE) { ... }
//     });
//     // in the loop, after glfwPollEvents() of the previous frame:
//     controls.Update(deltaTime);
class Controls
{
public:
    using KeyHandler = std::function<void(int key, int action, int mods)>;

    Controls(GLFWwindow* window, Camera& camera);
    ~Controls();

    Controls(const Controls&) = delete;
    Controls& operator=(const Controls&) = delete;

    // Polls arrow keys and applies panning. Call once per frame.
    void Update(float deltaTime);

    void SetKeyHandler(KeyHandler handler);
    void SetOrbitSensitivity(float value) { orbitSensitivity_ = value; }
    void SetPanSensitivity(float value) { panSensitivity_ = value; }
    void SetZoomSensitivity(float value) { zoomSensitivity_ = value; }
    void SetPanSpeed(float value) { panSpeed_ = value; }
    void SetCloseOnEscape(bool value) { closeOnEscape_ = value; }
    void SetEnabled(bool value) { enabled_ = value; }
    bool IsEnabled() const { return enabled_; }

    Camera& GetCamera() { return *camera_; }
    const Camera& GetCamera() const { return *camera_; }

private:
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorCallback(GLFWwindow* window, double x, double y);
    static void ScrollCallback(GLFWwindow* window, double xOffset, double yOffset);

    GLFWwindow* window_ = nullptr;
    Camera* camera_ = nullptr;

    bool leftDragging_ = false;
    bool rightDragging_ = false;
    double lastMouseX_ = 0.0;
    double lastMouseY_ = 0.0;

    float orbitSensitivity_ = 0.007f;
    float panSensitivity_ = 0.006f;
    float zoomSensitivity_ = 0.35f;
    float panSpeed_ = 2.2f;
    bool closeOnEscape_ = true;
    bool enabled_ = true;

    KeyHandler keyHandler_;
};
} // namespace oph
