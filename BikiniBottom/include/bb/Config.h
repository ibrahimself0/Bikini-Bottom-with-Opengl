#pragma once

#include <array>
#include <glm/glm.hpp>

namespace bb
{
// Shared world constants so every zone agrees on scale, depth and layout.
inline constexpr float kWorldHalfSize = 160.0f;   // world spans [-160, 160] on X and Z
inline constexpr float kWaterSurfaceY = 56.0f;    // underside of the ocean surface
inline constexpr float kAbyssY = -18.0f;          // deepest trench floor
inline constexpr int   kMaxPointLights = 24;
inline constexpr float kFogStart = 120.0f;   // wide visibility across the whole map
inline constexpr float kFogEnd = 520.0f;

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
    float elevation;     // flat pad height relative to the central plaza (y = 0)
    glm::vec3 accent;
};

// Spatial layout of the five city sectors around the central plaza (0, 0):
//   Zone 1 Residential        NW, north of the main road
//   Zone 2 Krusty Krab & Plaza SW, south of the main road
//   Zone 3 Amusement Park     NE, east of the rocket spur, north of the harbor
//   Zone 4 Marine Harbor      SE, south of Zone 3, east of Zone 2
//   Rocket Launch Pad         north-center, at the end of the northern spur
inline const std::array<ZoneInfo, 5>& Zones()
{
    static const std::array<ZoneInfo, 5> zones{{
        { ZoneId::Residential, "Residential Neighborhood", { -45.0f,   0.0f }, 74.0f,  0.0f, { 1.00f, 0.78f, 0.25f } },
        { ZoneId::KrustyKrab,  "Marine Restaurant & Plaza", { -82.0f,  96.0f }, 62.0f,  0.0f, { 0.95f, 0.30f, 0.24f } },
        { ZoneId::ReefPark,    "Amusement Park & Reefs",   {  85.0f, -62.0f }, 62.0f,  0.0f, { 1.00f, 0.42f, 0.62f } },
        { ZoneId::Harbor,      "Marine Harbor & Port",     {  80.0f,  95.0f }, 62.0f,  0.0f, { 0.30f, 0.72f, 0.95f } },
        { ZoneId::LaunchPad,   "Rocket Launch Pad",        {   0.0f,-136.0f }, 28.0f,  0.0f, { 0.90f, 0.88f, 0.40f } }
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
