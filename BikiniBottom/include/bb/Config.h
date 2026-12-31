#pragma once

#include <array>
#include <glm/glm.hpp>

namespace bb
{
// Shared world constants so every zone agrees on scale, depth and layout.
inline constexpr float kWorldHalfSize = 130.0f;   // world spans [-130, 130] on X and Z
inline constexpr float kWaterSurfaceY = 56.0f;    // underside of the ocean surface
inline constexpr float kAbyssY = -18.0f;          // deepest trench floor
inline constexpr int   kMaxPointLights = 24;
inline constexpr float kFogStart = 18.0f;
inline constexpr float kFogEnd = 145.0f;

enum class ZoneId
{
    Residential = 0,
    KrustyKrab,
    ReefPark,
    Harbor,
    LaunchPad,
    OpenSea
};

struct ZoneInfo
{
    ZoneId id;
    const char* name;
    glm::vec2 center;
    float radius;
    glm::vec3 accent;
};

// Zone anchors reserved for the five manual zones; used by terrain flattening,
// camera fast-travel and (later) context-aware audio.
inline const std::array<ZoneInfo, 5>& Zones()
{
    static const std::array<ZoneInfo, 5> zones{{
        { ZoneId::Residential, "Residential Neighborhood", { -55.0f, -45.0f }, 30.0f, { 1.00f, 0.78f, 0.25f } },
        { ZoneId::KrustyKrab,  "Krusty Krab & Plaza",      {  38.0f, -38.0f }, 28.0f, { 0.95f, 0.30f, 0.24f } },
        { ZoneId::ReefPark,    "Amusement Park & Reefs",   { -48.0f,  52.0f }, 36.0f, { 1.00f, 0.42f, 0.62f } },
        { ZoneId::Harbor,      "Marine Harbor",            {  55.0f,  48.0f }, 32.0f, { 0.30f, 0.72f, 0.95f } },
        { ZoneId::LaunchPad,   "Rocket Launch Pad",        {   0.0f,  96.0f }, 24.0f, { 0.90f, 0.88f, 0.40f } }
    }};
    return zones;
}

inline ZoneId ZoneAt(const glm::vec3& position)
{
    for (const ZoneInfo& zone : Zones())
    {
        const glm::vec2 delta = glm::vec2(position.x, position.z) - zone.center;
        if (glm::dot(delta, delta) <= zone.radius * zone.radius)
        {
            return zone.id;
        }
    }
    return ZoneId::OpenSea;
}

inline const char* ZoneName(ZoneId id)
{
    for (const ZoneInfo& zone : Zones())
    {
        if (zone.id == id)
        {
            return zone.name;
        }
    }
    return "Open Bikini Bottom";
}
} // namespace bb
