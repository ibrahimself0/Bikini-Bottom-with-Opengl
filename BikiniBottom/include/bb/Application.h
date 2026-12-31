#pragma once

#include <bb/CameraRig.h>
#include <bb/InputManager.h>
#include <bb/World.h>

#include <memory>

#include <GLFW/glfw3.h>
#include <oph/Camera.h>

namespace bb
{
// Window lifecycle, main loop and global action keys.
class Application
{
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int Run();

private:
    void OnAction(int key);
    void ApplyPendingMode();
    void PrintHelp() const;
    float terrainHeightAt(float x, float z) const;

    GLFWwindow* window_ = nullptr;
    std::unique_ptr<oph::Camera> orbitCamera_;
    std::unique_ptr<World> world_;
    std::unique_ptr<InputManager> input_;
    std::unique_ptr<CameraRig> cameraRig_;

    CameraMode pendingMode_ = CameraMode::FreeRoam;
    bool modeChangePending_ = false;
    ZoneId lastZone_ = ZoneId::OpenSea;
};
} // namespace bb
