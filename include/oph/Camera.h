#pragma once

#include <glm/glm.hpp>

namespace oph
{
// Orbit camera: it always looks at `target` from a spherical offset
// (yaw, pitch, distance).
//
//     Camera camera;                 // sane defaults for a unit-ish scene
//     camera.Orbit(dx, dy);          // left-drag
//     camera.Pan(dx, dy);            // right-drag / arrow keys
//     camera.Zoom(amount);           // scroll wheel
//     camera.View(), camera.Projection(aspect)
class Camera
{
public:
    Camera();

    glm::mat4 View() const;
    glm::mat4 Projection(float aspect) const;

    glm::vec3 Position() const { return position_; }
    glm::vec3 Target() const { return target_; }
    float GetYaw() const { return yaw_; }
    float GetPitch() const { return pitch_; }
    float GetDistance() const { return distance_; }

    void Orbit(float yawDelta, float pitchDelta);
    void Pan(float rightDelta, float upDelta);
    void Zoom(float amount);
    void Reset();

    void SetTarget(const glm::vec3& target);
    void SetDistance(float distance);
    void SetYawPitch(float yaw, float pitch);
    void SetFov(float degrees);
    void SetClipPlanes(float nearPlane, float farPlane);
    void SetDistanceLimits(float minDistance, float maxDistance);
    void SetPitchLimits(float minPitch, float maxPitch);

private:
    void UpdatePosition();

    float yaw_ = 0.0f;
    float pitch_ = 0.12f;
    float distance_ = 7.2f;
    glm::vec3 target_{ 0.0f, 0.62f, 0.0f };
    glm::vec3 position_{ 0.0f };

    float fovDegrees_ = 45.0f;
    float nearPlane_ = 0.1f;
    float farPlane_ = 100.0f;
    float minDistance_ = 3.5f;
    float maxDistance_ = 14.0f;
    float minPitch_ = -1.35f;
    float maxPitch_ = 1.35f;
};
} // namespace oph
