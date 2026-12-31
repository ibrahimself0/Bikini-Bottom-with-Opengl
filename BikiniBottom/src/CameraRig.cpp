#include <bb/CameraRig.h>
#include <bb/CollisionWorld.h>
#include <bb/Config.h>
#include <bb/MathUtils.h>
#include <bb/Terrain.h>
#include <bb/Vehicle.h>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>

namespace bb
{
CameraRig::CameraRig(oph::Camera& orbitCamera)
    : orbitCamera_(orbitCamera)
{
    orbitCamera_.SetClipPlanes(0.2f, 600.0f);
    orbitCamera_.SetDistanceLimits(2.0f, 90.0f);
    orbitCamera_.SetPitchLimits(-1.35f, 1.35f);
    orbitCamera_.SetFov(60.0f);
    orbitCamera_.Reset();
    orbitCamera_.SetTarget({ 0.0f, 2.0f, 0.0f });
    orbitCamera_.SetDistance(34.0f);
    orbitCamera_.SetYawPitch(0.55f, 0.32f);
    Reset();
}

const char* CameraRig::ModeName() const
{
    switch (mode_)
    {
        case CameraMode::FreeRoam:  return "Free Roam";
        case CameraMode::Orbit:     return "Orbit";
        case CameraMode::DriverSeat: return "Driver's Seat";
    }
    return "Unknown";
}

void CameraRig::SetMode(CameraMode mode, InputManager& input)
{
    mode_ = mode;
    input.SetOrbitControlsActive(mode == CameraMode::Orbit);
    if (mode == CameraMode::FreeRoam)
    {
        // Keep the current orbit target as a sensible entry point, or restore
        // the explorer body if returning from another mode.
        look_.x = orbitCamera_.GetYaw();
        look_.y = -0.06f;
    }
    else if (mode == CameraMode::DriverSeat)
    {
        driverLook_ = { 0.0f, 0.0f };
    }
}

void CameraRig::Reset()
{
    body_ = PhysicsBody{};
    body_.position = { 0.0f, 4.0f, 22.0f };
    look_ = { 0.0f, -0.06f };
    driverLook_ = { 0.0f, 0.0f };
    orbitCamera_.Reset();
    orbitCamera_.SetTarget({ 0.0f, 2.0f, 0.0f });
    orbitCamera_.SetDistance(34.0f);
    orbitCamera_.SetYawPitch(0.55f, 0.32f);
}

void CameraRig::SetFreeRoamPosition(const glm::vec3& position)
{
    body_.position = position;
    body_.velocity = glm::vec3(0.0f);
}

void CameraRig::SetOrbitTarget(const glm::vec3& target)
{
    orbitCamera_.SetTarget(target);
}

void CameraRig::Update(float dt, const InputManager& input, const PatrolVehicle& vehicle,
                       const CollisionWorld& world, const Terrain& terrain)
{
    vehicleEyeCache_ = vehicle.EyePosition();
    vehicleForwardCache_ = vehicle.Forward();
    const glm::vec2 mouse = input.MouseDelta();
    if (mode_ == CameraMode::FreeRoam)
    {
        look_.x = math::WrapAngle(look_.x + mouse.x * 0.0032f);
        look_.y = math::Clamp(look_.y - mouse.y * 0.0032f, -1.35f, 1.35f);

        // Arrow keys rotate the view when the mouse is not locked.
        const float keyTurn = 1.4f * dt;
        if (input.KeyDown(GLFW_KEY_LEFT))  look_.x = math::WrapAngle(look_.x - keyTurn);
        if (input.KeyDown(GLFW_KEY_RIGHT)) look_.x = math::WrapAngle(look_.x + keyTurn);
        if (input.KeyDown(GLFW_KEY_UP))    look_.y = math::Clamp(look_.y + keyTurn * 0.6f, -1.35f, 1.35f);
        if (input.KeyDown(GLFW_KEY_DOWN))  look_.y = math::Clamp(look_.y - keyTurn * 0.6f, -1.35f, 1.35f);

        const float cosPitch = std::cos(look_.y);
        const glm::vec3 forward{ std::sin(look_.x) * cosPitch, std::sin(look_.y), -std::cos(look_.x) * cosPitch };
        const glm::vec3 flatForward = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));
        const glm::vec3 right = glm::normalize(glm::cross(flatForward, glm::vec3(0.0f, 1.0f, 0.0f)));

        glm::vec3 move{ 0.0f };
        if (input.KeyDown(GLFW_KEY_W)) move += flatForward;
        if (input.KeyDown(GLFW_KEY_S)) move -= flatForward;
        if (input.KeyDown(GLFW_KEY_D)) move += right;
        if (input.KeyDown(GLFW_KEY_A)) move -= right;
        if (input.KeyDown(GLFW_KEY_SPACE) || input.KeyDown(GLFW_KEY_E)) move += glm::vec3(0.0f, 1.0f, 0.0f);
        if (input.KeyDown(GLFW_KEY_Q) || input.KeyDown(GLFW_KEY_LEFT_CONTROL)) move -= glm::vec3(0.0f, 1.0f, 0.0f);

        const float speed = input.KeyDown(GLFW_KEY_LEFT_SHIFT) ? 22.0f : 11.0f;
        physics_.Step(body_, move, speed, dt, world, terrain);
    }
    else if (mode_ == CameraMode::DriverSeat)
    {
        driverLook_.x = math::Clamp(driverLook_.x + mouse.x * 0.0028f, -1.25f, 1.25f);
        driverLook_.y = math::Clamp(driverLook_.y - mouse.y * 0.0028f, -0.85f, 0.85f);
        const float recenter = 1.0f - std::exp(-1.2f * dt);
        driverLook_ = math::Lerp(driverLook_, glm::vec2(0.0f), recenter * 0.25f);
    }
}

glm::vec3 CameraRig::Position() const
{
    if (mode_ == CameraMode::Orbit)
    {
        return orbitCamera_.Position();
    }
    if (mode_ == CameraMode::DriverSeat)
    {
        return vehicleEyeCache_;
    }
    return body_.position + glm::vec3(0.0f, body_.height * 0.84f, 0.0f);
}

glm::vec3 CameraRig::Forward() const
{
    if (mode_ == CameraMode::DriverSeat)
    {
        const glm::vec3 base = vehicleForwardCache_;
        const glm::mat4 yaw = glm::rotate(glm::mat4(1.0f), driverLook_.x, glm::vec3(0.0f, 1.0f, 0.0f));
        return glm::normalize(glm::vec3(yaw * glm::vec4(base, 0.0f)) + glm::vec3(0.0f, driverLook_.y, 0.0f));
    }
    const float cp = std::cos(look_.y);
    return { std::sin(look_.x) * cp, std::sin(look_.y), -std::cos(look_.x) * cp };
}

glm::mat4 CameraRig::View() const
{
    if (mode_ == CameraMode::Orbit)
    {
        return orbitCamera_.View();
    }
    if (mode_ == CameraMode::DriverSeat)
    {
        const glm::vec3 eye = vehicleEyeCache_;
        return glm::lookAt(eye, eye + Forward(), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    const glm::vec3 eye = body_.position + glm::vec3(0.0f, body_.height * 0.84f, 0.0f);
    return glm::lookAt(eye, eye + Forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 CameraRig::Projection(float aspect) const
{
    return orbitCamera_.Projection(aspect);
}
} // namespace bb
