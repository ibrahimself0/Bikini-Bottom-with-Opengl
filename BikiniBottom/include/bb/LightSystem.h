#pragma once

#include <bb/Config.h>

#include <glm/glm.hpp>
#include <oph/Shader.h>

#include <array>
#include <vector>

namespace bb
{
struct PointLight
{
    glm::vec3 position{ 0.0f };
    glm::vec3 color{ 1.0f, 0.9f, 0.7f };
    float range = 24.0f;
    float intensity = 1.0f;
    bool enabled = true;
};

// Central lighting rig: one sun direction plus a bounded array of point lamps.
// Depth-dependent ambient/fog tint is uploaded from the camera's Y coordinate.
class LightSystem
{
public:
    LightSystem();

    void SetSun(const glm::vec3& directionTowardSun, const glm::vec3& color, float intensity);
    int AddPointLight(const PointLight& light);
    void SetPointLight(int id, const PointLight& light);
    void EnablePointLight(int id, bool enabled);
    void Toggle() { enabled_ = !enabled_; }
    bool IsEnabled() const { return enabled_; }
    void SetCausticsEnabled(bool value) { causticsEnabled_ = value; }
    bool CausticsEnabled() const { return causticsEnabled_; }

    // Uploads lights + underwater atmosphere uniforms to an active shader.
    // Must be called after shader.Activate().
    void Upload(oph::Shader& shader, const glm::vec3& cameraPosition, float time) const;

private:
    glm::vec3 sunDirection_{ 0.32f, 0.90f, 0.28f };
    glm::vec3 sunColor_{ 0.72f, 0.94f, 1.00f };
    float sunIntensity_ = 0.95f;
    bool enabled_ = true;
    bool causticsEnabled_ = true;
    std::array<PointLight, kMaxPointLights> pointLights_{};
    int pointLightCount_ = 0;
};
} // namespace bb
