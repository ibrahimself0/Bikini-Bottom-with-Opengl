#pragma once

#include <bb/InputManager.h>
#include <bb/Physics.h>

#include <glm/glm.hpp>
#include <oph/Camera.h>

namespace bb
{
class CollisionWorld;
class PatrolVehicle;
class Terrain;

enum class CameraMode { FreeRoam = 0, Orbit = 1, DriverSeat = 2 };

// Three viewing modes:
//  * Free Roam   - WASD/QE/Space + mouse look, driven by an underwater PhysicsBody
//  * Orbit       - oph::Camera + oph::Controls (drag orbit, right-drag pan, scroll zoom)
//  * Driver's Seat - rides inside the patrol submarine with free head look
class CameraRig
{
public:
    explicit CameraRig(oph::Camera& orbitCamera);

    void SetMode(CameraMode mode, InputManager& input);
    CameraMode Mode() const { return mode_; }
    const char* ModeName() const;

    void Update(float dt, const InputManager& input, const PatrolVehicle& vehicle,
                const CollisionWorld& world, const Terrain& terrain);
    void Reset();
    void SetFreeRoamPosition(const glm::vec3& position);
    void SetOrbitTarget(const glm::vec3& target);

    glm::mat4 View() const;
    glm::mat4 Projection(float aspect) const;
    glm::vec3 Position() const;
    glm::vec3 Forward() const;

private:
    oph::Camera& orbitCamera_;
    CameraMode mode_ = CameraMode::FreeRoam;
    PhysicsBody body_;
    glm::vec2 look_{ 0.0f, -0.06f };      // yaw, pitch (radians)
    glm::vec2 driverLook_{ 0.0f, 0.0f };
    glm::vec3 vehicleEyeCache_{ 0.0f };
    glm::vec3 vehicleForwardCache_{ 0.0f, 0.0f, 1.0f };
    PhysicsSystem physics_;
};
} // namespace bb
