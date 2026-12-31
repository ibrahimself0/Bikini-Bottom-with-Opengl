#include <bb/Roads.h>
#include <bb/Config.h>
#include <bb/Geometry.h>
#include <bb/Material.h>
#include <bb/MathUtils.h>
#include <bb/Terrain.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace bb
{
namespace
{
constexpr float kPavementLift = 0.16f;
constexpr float kCurbLift = 0.24f;
constexpr float kStripeLift = 0.22f;
constexpr float kRoundaboutRadius = 11.0f;
constexpr float kRingInner = 11.0f;
constexpr float kRingOuter = 17.5f;
constexpr float kAvenueWidth = 7.0f;
constexpr float kBoundaryWidth = 5.0f;
constexpr float kCurbWidth = 0.55f;

using geometry::MeshData;

float GroundY(const Terrain& terrain, const glm::vec2& p, float lift)
{
    return terrain.HeightAt(p.x, p.y) + lift;
}

// Adds a terrain-conforming strip along `path` (XZ coordinates).
void AppendRibbon(MeshData& mesh, const std::vector<glm::vec2>& path, float width,
                  float lift, const Terrain& terrain, const glm::vec3& color, float tile = 3.0f)
{
    if (path.size() < 2)
    {
        return;
    }
    const float half = width * 0.5f;
    const glm::vec2 uv{ 1.0f / tile, 1.0f / tile };

    for (std::size_t i = 0; i + 1 < path.size(); ++i)
    {
        const glm::vec2 p0 = path[i];
        const glm::vec2 p1 = path[i + 1];
        const glm::vec2 delta = p1 - p0;
        const float len = glm::length(delta);
        if (len < 0.0001f)
        {
            continue;
        }
        const glm::vec2 dir = delta / len;
        const glm::vec2 right{ -dir.y, dir.x };
        const glm::vec2 left0 = p0 - right * half;
        const glm::vec2 right0 = p0 + right * half;
        const glm::vec2 left1 = p1 - right * half;
        const glm::vec2 right1 = p1 + right * half;
        const glm::vec3 normal = terrain.NormalAt(p0.x + dir.x * len * 0.5f,
                                                  p0.y + dir.y * len * 0.5f);
        geometry::AppendFace(mesh,
                             { left0.x, GroundY(terrain, left0, lift), left0.y },
                             { right0.x, GroundY(terrain, right0, lift), right0.y },
                             { right1.x, GroundY(terrain, right1, lift), right1.y },
                             { left1.x, GroundY(terrain, left1, lift), left1.y },
                             normal, color, uv);
    }
}

// Adds a terrain-conforming annular strip (innerR == 0 makes a full disc).
void AppendRing(MeshData& mesh, const Terrain& terrain, float innerR, float outerR,
                int segments, float lift, const glm::vec3& color, float tile = 3.0f)
{
    const glm::vec2 uv{ 1.0f / tile, 1.0f / tile };
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = 6.28318530718f * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = 6.28318530718f * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec2 d0{ std::cos(a0), std::sin(a0) };
        const glm::vec2 d1{ std::cos(a1), std::sin(a1) };
        const glm::vec2 in0 = d0 * innerR;
        const glm::vec2 in1 = d1 * innerR;
        const glm::vec2 out0 = d0 * outerR;
        const glm::vec2 out1 = d1 * outerR;
        const glm::vec2 mid = (d0 + d1) * (0.5f * (innerR + outerR));
        geometry::AppendFace(mesh,
                             { in0.x, GroundY(terrain, in0, lift), in0.y },
                             { in1.x, GroundY(terrain, in1, lift), in1.y },
                             { out1.x, GroundY(terrain, out1, lift), out1.y },
                             { out0.x, GroundY(terrain, out0, lift), out0.y },
                             terrain.NormalAt(mid.x, mid.y), color, uv);
    }
}

std::vector<glm::vec2> LinePath(glm::vec2 from, glm::vec2 to, float step = 2.0f)
{
    const float length = glm::length(to - from);
    const int count = std::max(1, static_cast<int>(std::ceil(length / step)));
    std::vector<glm::vec2> path;
    path.reserve(static_cast<std::size_t>(count) + 1);
    for (int i = 0; i <= count; ++i)
    {
        path.push_back(math::Lerp(from, to, static_cast<float>(i) / static_cast<float>(count)));
    }
    return path;
}

// Dashed centerline plus raised side curbs along one road.
void AppendRoadDetails(MeshData& markings, const Terrain& terrain,
                       const std::vector<glm::vec2>& path, float width,
                       const glm::vec3& accent)
{
    const float curbOffset = width * 0.5f + kCurbWidth * 0.5f;
    std::vector<glm::vec2> leftCurb;
    std::vector<glm::vec2> rightCurb;
    leftCurb.reserve(path.size());
    rightCurb.reserve(path.size());

    float traveled = 0.0f;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        const glm::vec2 prev = path[i > 0 ? i - 1 : 0];
        const glm::vec2 next = path[i + 1 < path.size() ? i + 1 : path.size() - 1];
        const glm::vec2 delta = next - prev;
        const float len = glm::length(delta);
        const glm::vec2 dir = len > 0.0001f ? delta / len : glm::vec2(0.0f, 1.0f);
        const glm::vec2 right{ -dir.y, dir.x };
        leftCurb.push_back(path[i] - right * curbOffset);
        rightCurb.push_back(path[i] + right * curbOffset);

        if (i > 0)
        {
            traveled += glm::length(path[i] - path[i - 1]);
        }
        // 2.4-unit dash every 6.5 units.
        if (i + 1 < path.size() && std::fmod(traveled, 6.5f) < 2.4f)
        {
            AppendRibbon(markings, { path[i], path[i + 1] }, 0.32f, kStripeLift,
                         terrain, { 0.92f, 0.97f, 1.00f }, 4.0f);
        }
    }
    AppendRibbon(markings, leftCurb, kCurbWidth, kCurbLift, terrain, accent, 2.0f);
    AppendRibbon(markings, rightCurb, kCurbWidth, kCurbLift, terrain, accent, 2.0f);
}

// Angle of each sector center, sorted around the compass.
std::vector<float> SortedZoneAngles()
{
    std::vector<float> angles;
    angles.reserve(Zones().size());
    for (const ZoneInfo& zone : Zones())
    {
        angles.push_back(std::atan2(zone.center.y, zone.center.x));
    }
    std::sort(angles.begin(), angles.end());
    return angles;
}
} // namespace

Roads::Roads(const Terrain& terrain)
{
    MeshData pavement;
    MeshData markings;
    const glm::vec3 asphalt{ 0.42f, 0.52f, 0.60f };
    const glm::vec3 boundaryAsphalt{ 0.36f, 0.46f, 0.56f };
    const glm::vec3 ringAccent{ 0.45f, 0.88f, 0.98f };

    // Central roundabout and the ring boulevard surrounding it.
    AppendRing(pavement, terrain, 0.0f, kRoundaboutRadius, 48, kPavementLift,
               asphalt * 1.12f, 3.0f);
    AppendRing(pavement, terrain, kRingInner, kRingOuter, 72, kPavementLift,
               asphalt, 3.0f);
    AppendRing(markings, terrain, kRoundaboutRadius - 0.55f, kRoundaboutRadius,
               48, kCurbLift, ringAccent, 2.0f);
    AppendRing(markings, terrain, kRingInner, kRingInner + 0.45f,
               72, kCurbLift, ringAccent, 2.0f);
    AppendRing(markings, terrain, kRingOuter - 0.45f, kRingOuter,
               72, kCurbLift, ringAccent, 2.0f);
    for (int i = 0; i < 36; ++i)
    {
        const float a0 = 6.28318530718f * static_cast<float>(i) / 36.0f;
        const float a1 = a0 + 0.065f;
        const float r = (kRingInner + kRingOuter) * 0.5f;
        const glm::vec2 p0{ std::cos(a0) * r, std::sin(a0) * r };
        const glm::vec2 p1{ std::cos(a1) * r, std::sin(a1) * r };
        AppendRibbon(markings, { p0, p1 }, 0.30f, kStripeLift, terrain,
                     { 0.92f, 0.97f, 1.00f }, 4.0f);
    }

    // Five avenues from the ring boulevard to the zone centers, edged with each
    // sector's accent color.
    for (const ZoneInfo& zone : Zones())
    {
        const glm::vec2 center{ zone.center.x, zone.center.y };
        const glm::vec2 dir = glm::normalize(center);
        const glm::vec2 start = dir * (kRingOuter - 0.5f);
        const glm::vec2 end = center + dir * 4.0f;
        const std::vector<glm::vec2> path = LinePath(start, end);
        AppendRibbon(pavement, path, kAvenueWidth, kPavementLift, terrain,
                     asphalt, 3.0f);
        AppendRoadDetails(markings, terrain, path, kAvenueWidth, zone.accent);
    }

    // Five boundary roads along the bisectors between neighbouring sectors,
    // splitting the surrounding seabed into the five wedge-shaped sectors.
    const std::vector<float> angles = SortedZoneAngles();
    for (std::size_t i = 0; i < angles.size(); ++i)
    {
        float a0 = angles[i];
        float a1 = (i + 1 < angles.size()) ? angles[i + 1] : angles[0] + 6.28318530718f;
        const float bisector = 0.5f * (a0 + a1);
        const glm::vec2 dir{ std::cos(bisector), std::sin(bisector) };
        const std::vector<glm::vec2> path = LinePath(dir * (kRingOuter - 0.5f),
                                                     dir * 112.0f);
        AppendRibbon(pavement, path, kBoundaryWidth, kPavementLift, terrain,
                     boundaryAsphalt, 3.0f);
        AppendRoadDetails(markings, terrain, path, kBoundaryWidth, ringAccent);
    }

    pavement_ = std::make_unique<SceneObject>(std::move(pavement), materials::Road(),
                                              glm::vec3(0.0f), "Sector Road Pavement");
    markings_ = std::make_unique<SceneObject>(std::move(markings),
                                              materials::Flat(glm::vec3(1.0f), 32.0f, 0.04f),
                                              glm::vec3(0.0f), "Sector Road Markings");
}
} // namespace bb
