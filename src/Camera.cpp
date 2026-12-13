#include <oph/Camera.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace oph
{
namespace
{
// Prevents lookAt() from receiving an up vector parallel to the view direction.
constexpr float PitchHardLimit = 1.55f;
} // namespace

Camera::Camera()
{
    Reset();
}

void Camera::Reset()
{
    yaw_ = 0.0f;
    pitch_ = 0.12f;
    distance_ = 7.2f;
    target_ = glm::vec3(0.0f, 0.62f, 0.0f);
    UpdatePosition();
}

void Camera::UpdatePosition()
{
    const float horizontal = distance_ * std::cos(pitch_);
    position_ = target_ + glm::vec3(std::sin(yaw_) * horizontal,
                                    std::sin(pitch_) * distance_,
                                    std::cos(yaw_) * horizontal);
}

glm::mat4 Camera::View() const
{
    return glm::lookAt(position_, target_, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::Projection(float aspect) const
{
    if (aspect <= 0.0f)
    {
        aspect = 1.0f;
    }
    return glm::perspective(glm::radians(fovDegrees_), aspect, nearPlane_, farPlane_);
}

void Camera::Orbit(float yawDelta, float pitchDelta)
{
    yaw_ += yawDelta;
    pitch_ = std::clamp(pitch_ + pitchDelta, minPitch_, maxPitch_);
    UpdatePosition();
}

void Camera::Pan(float rightDelta, float upDelta)
{
    const glm::vec3 forward = glm::normalize(target_ - position_);
    glm::vec3 right = glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f));
    if (glm::length(right) < 0.00001f)
    {
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    }
    right = glm::normalize(right);
    const glm::vec3 up = glm::normalize(glm::cross(right, forward));

    target_ += right * rightDelta + up * upDelta;
    UpdatePosition();
}

void Camera::Zoom(float amount)
{
    distance_ = std::clamp(distance_ + amount, minDistance_, maxDistance_);
    UpdatePosition();
}

void Camera::SetTarget(const glm::vec3& target)
{
    target_ = target;
    UpdatePosition();
}

void Camera::SetDistance(float distance)
{
    distance_ = std::clamp(distance, minDistance_, maxDistance_);
    UpdatePosition();
}

void Camera::SetYawPitch(float yaw, float pitch)
{
    yaw_ = yaw;
    pitch_ = std::clamp(pitch, minPitch_, maxPitch_);
    UpdatePosition();
}

void Camera::SetFov(float degrees)
{
    fovDegrees_ = std::clamp(degrees, 10.0f, 120.0f);
}

void Camera::SetClipPlanes(float nearPlane, float farPlane)
{
    if (nearPlane <= 0.0f || farPlane <= nearPlane)
    {
        throw std::invalid_argument("Camera::SetClipPlanes: requires 0 < near < far");
    }
    nearPlane_ = nearPlane;
    farPlane_ = farPlane;
}

void Camera::SetDistanceLimits(float minDistance, float maxDistance)
{
    if (minDistance <= 0.0f || maxDistance < minDistance)
    {
        throw std::invalid_argument("Camera::SetDistanceLimits: requires 0 < min <= max");
    }
    minDistance_ = minDistance;
    maxDistance_ = maxDistance;
    distance_ = std::clamp(distance_, minDistance_, maxDistance_);
    UpdatePosition();
}

void Camera::SetPitchLimits(float minPitch, float maxPitch)
{
    if (minPitch > maxPitch)
    {
        std::swap(minPitch, maxPitch);
    }
    minPitch_ = std::clamp(minPitch, -PitchHardLimit, PitchHardLimit);
    maxPitch_ = std::clamp(maxPitch, -PitchHardLimit, PitchHardLimit);
    pitch_ = std::clamp(pitch_, minPitch_, maxPitch_);
    UpdatePosition();
}
} // namespace oph
