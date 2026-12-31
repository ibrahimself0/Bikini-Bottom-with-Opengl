#include <bb/LightSystem.h>
#include <bb/MathUtils.h>

#include <stdexcept>

namespace bb
{
LightSystem::LightSystem()
{
    // A few ambient accents in the central plaza so lighting is visible before
    // the individual zones add their own lamps.
    AddPointLight({ { 0.0f, 6.0f, 0.0f }, { 1.0f, 0.84f, 0.45f }, 28.0f, 1.10f, true });
    AddPointLight({ { -55.0f, 8.0f, -45.0f }, { 1.0f, 0.72f, 0.32f }, 34.0f, 0.95f, true });
    AddPointLight({ { 38.0f, 8.0f, -38.0f }, { 1.0f, 0.55f, 0.35f }, 34.0f, 1.00f, true });
}

void LightSystem::SetSun(const glm::vec3& directionTowardSun, const glm::vec3& color, float intensity)
{
    sunDirection_ = glm::normalize(directionTowardSun);
    sunColor_ = color;
    sunIntensity_ = intensity;
}

int LightSystem::AddPointLight(const PointLight& light)
{
    if (pointLightCount_ >= kMaxPointLights)
    {
        throw std::runtime_error("LightSystem: maximum point light count reached");
    }
    const int id = pointLightCount_++;
    pointLights_[static_cast<std::size_t>(id)] = light;
    return id;
}

void LightSystem::SetPointLight(int id, const PointLight& light)
{
    if (id < 0 || id >= pointLightCount_)
    {
        throw std::out_of_range("LightSystem::SetPointLight: invalid id");
    }
    pointLights_[static_cast<std::size_t>(id)] = light;
}

void LightSystem::EnablePointLight(int id, bool enabled)
{
    if (id >= 0 && id < pointLightCount_)
    {
        pointLights_[static_cast<std::size_t>(id)].enabled = enabled;
    }
}

void LightSystem::Upload(oph::Shader& shader, const glm::vec3& cameraPosition, float time) const
{
    // Shallower water is bright turquoise; deep trenches fade toward indigo.
    const float depth = math::Clamp((kWaterSurfaceY - cameraPosition.y) / (kWaterSurfaceY - kAbyssY), 0.0f, 1.0f);
    const glm::vec3 shallowFog{ 0.10f, 0.52f, 0.70f };
    const glm::vec3 deepFog{ 0.015f, 0.10f, 0.24f };
    const glm::vec3 fogColor = math::Lerp(shallowFog, deepFog, depth);
    const glm::vec3 ambient = math::Lerp(glm::vec3(0.30f, 0.46f, 0.50f), glm::vec3(0.06f, 0.14f, 0.24f), depth);

    shader.SetVec3("uCameraPosition", cameraPosition);
    shader.SetFloat("uTime", time);
    shader.SetBool("uLighting", enabled_);
    shader.SetVec3("uLightDir", sunDirection_);
    shader.SetVec3("uSunColor", sunColor_ * (enabled_ ? sunIntensity_ : 0.0f));
    shader.SetVec3("uAmbientColor", ambient);
    shader.SetVec3("uFogColor", fogColor);
    shader.SetFloat("uFogStart", kFogStart);
    shader.SetFloat("uFogEnd", kFogEnd);
    shader.SetFloat("uCausticsStrength", (causticsEnabled_ && enabled_) ? (1.0f - 0.55f * depth) : 0.0f);

    int activeCount = 0;
    for (int i = 0; i < pointLightCount_; ++i)
    {
        const PointLight& light = pointLights_[static_cast<std::size_t>(i)];
        if (!light.enabled || !enabled_)
        {
            continue;
        }
        const std::string index = std::to_string(activeCount);
        shader.SetVec3(("uPointPos[" + index + "]").c_str(), light.position);
        shader.SetVec3(("uPointColor[" + index + "]").c_str(),
                       light.color * light.intensity);
        shader.SetFloat(("uPointRange[" + index + "]").c_str(), light.range);
        ++activeCount;
    }
    shader.SetInt("uPointLightCount", activeCount);
}
} // namespace bb
