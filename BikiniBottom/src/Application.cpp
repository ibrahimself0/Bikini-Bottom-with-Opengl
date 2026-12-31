#include <bb/Application.h>
#include <bb/Config.h>

#include <glad/glad.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace bb
{
namespace
{
void FramebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}
} // namespace

Application::Application()
{
    if (!glfwInit())
    {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(1280, 800, "Bikini Bottom - Interactive Underwater City", nullptr, nullptr);
    if (window_ == nullptr)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window_);
    if (!gladLoadGL())
    {
        throw std::runtime_error("Failed to initialize GLAD");
    }
    glfwSetFramebufferSizeCallback(window_, FramebufferSizeCallback);
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // All GL objects are created after the context and destroyed before it.
    orbitCamera_ = std::make_unique<oph::Camera>();
    world_ = std::make_unique<World>();
    input_ = std::make_unique<InputManager>(window_, *orbitCamera_);
    cameraRig_ = std::make_unique<CameraRig>(*orbitCamera_);

    input_->SetActionHandler([this](int key) { OnAction(key); });
    cameraRig_->SetMode(CameraMode::FreeRoam, *input_);
    PrintHelp();
}

Application::~Application()
{
    // Members release their GL resources before the context is destroyed.
    if (window_ != nullptr)
    {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }
    glfwTerminate();
}

void Application::PrintHelp() const
{
    std::cout << "Bikini Bottom - Interactive Underwater City\n"
              << "  Camera:  1 Free Roam | 2 Orbit | 3 Driver's Seat\n"
              << "  Move:    W A S D / Space or E up / Q or Ctrl down / Shift sprint\n"
              << "  Look:    F toggle pointer lock, or left mouse drag / arrow keys\n"
              << "  Orbit:   left drag rotate, right drag pan, scroll zoom\n"
              << "  Sectors: F1 Residential | F2 Krusty Krab | F3 Reef Park\n"
              << "           F4 Harbor | F5 Launch Pad\n"
              << "  Toggles: M sector map | B skybox | L lighting | C caustics\n"
              << "           P collision wireframe | R reset | H help | Esc exit\n";
}

void Application::OnAction(int key)
{
    switch (key)
    {
        case GLFW_KEY_1: pendingMode_ = CameraMode::FreeRoam;  modeChangePending_ = true; break;
        case GLFW_KEY_2: pendingMode_ = CameraMode::Orbit;     modeChangePending_ = true; break;
        case GLFW_KEY_3: pendingMode_ = CameraMode::DriverSeat; modeChangePending_ = true; break;
        case GLFW_KEY_F: input_->TogglePointerLock(); break;
        case GLFW_KEY_L:
            world_->GetLights().Toggle();
            std::cout << "[Lights] " << (world_->GetLights().IsEnabled() ? "ON" : "OFF") << '\n';
            break;
        case GLFW_KEY_C:
            world_->GetLights().SetCausticsEnabled(!world_->GetLights().CausticsEnabled());
            std::cout << "[Caustics] " << (world_->GetLights().CausticsEnabled() ? "ON" : "OFF") << '\n';
            break;
        case GLFW_KEY_P:
            world_->ToggleColliderDebug();
            std::cout << "[Collision Wireframe] "
                      << (world_->ColliderDebugVisible() ? "ON" : "OFF") << '\n';
            break;
        case GLFW_KEY_M:
            world_->ToggleMap();
            std::cout << "[Sector Map] " << (world_->MapVisible() ? "ON" : "OFF") << '\n';
            break;
        case GLFW_KEY_B:
            world_->ToggleSkybox();
            std::cout << "[Skybox] " << (world_->SkyboxEnabled() ? "ON" : "OFF") << '\n';
            break;
        case GLFW_KEY_R: cameraRig_->Reset(); break;
        case GLFW_KEY_H: PrintHelp(); break;
        default: break;
    }

    // F1..F5 fast-travel to the reserved zone anchors.
    for (std::size_t i = 0; i < Zones().size(); ++i)
    {
        if (key == GLFW_KEY_F1 + static_cast<int>(i))
        {
            const ZoneInfo& zone = Zones()[i];
            const glm::vec3 target{ zone.center.x, 2.0f, zone.center.y };
            cameraRig_->SetFreeRoamPosition({ zone.center.x, terrainHeightAt(zone.center.x, zone.center.y) + 4.0f,
                                              zone.center.y + 10.0f });
            cameraRig_->SetOrbitTarget(target);
            std::cout << "[Zone] " << zone.name << '\n';
            break;
        }
    }
}

float Application::terrainHeightAt(float x, float z) const
{
    return world_->GetTerrain().HeightAt(x, z);
}

void Application::ApplyPendingMode()
{
    if (!modeChangePending_)
    {
        return;
    }
    modeChangePending_ = false;
    cameraRig_->SetMode(pendingMode_, *input_);
    std::cout << "[Camera] " << cameraRig_->ModeName() << '\n';
}

int Application::Run()
{
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window_))
    {
        const double current = glfwGetTime();
        const float dt = std::clamp(static_cast<float>(current - previous), 0.0f, 0.05f);
        previous = current;

        glfwPollEvents();
        ApplyPendingMode();

        cameraRig_->Update(dt, *input_, world_->GetVehicle(), world_->GetCollisions(), world_->GetTerrain());
        world_->Update(dt);

        const ZoneId zone = world_->CurrentZone(cameraRig_->Position());
        if (zone != lastZone_)
        {
            lastZone_ = zone;
            std::cout << "[Sector] " << ZoneName(zone) << '\n';
        }

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
        world_->Render(*cameraRig_, aspect, static_cast<float>(current));

        input_->EndFrame();
        glfwSwapBuffers(window_);
    }
    return EXIT_SUCCESS;
}
} // namespace bb
