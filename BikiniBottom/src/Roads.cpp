#include <bb/Roads.h>
#include <bb/Geometry.h>
#include <bb/Material.h>
#include <bb/MathUtils.h>
#include <bb/Terrain.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace bb
{
namespace
{
// Fixed heights for the flat map: every road piece shares a level so overlapping
// corridors merge seamlessly instead of z-fighting or showing stair-step seams.
constexpr float kPavementY = 0.050f;
constexpr float kBorderY   = 0.065f;
constexpr float kMarkingY  = 0.085f;
constexpr float kSandY     = 0.110f;

constexpr float kDarkWidth   = 0.20f; // dark outline against the asphalt
constexpr float kCurbWidth   = 0.58f; // narrow light-gray curb strip
constexpr float kOuterWidth  = 0.12f; // thin dark line against the seabed
constexpr float kBorderOuter = 0.78f; // total border width beyond the asphalt
constexpr float kUvTile      = 8.0f;  // matches the seabed texture scale
constexpr float kStep        = 2.0f;

// Main Road runs diagonally SW -> NE through the central plaza. Its NW normal
// points toward Zone 1 (the "north side" where the five houses line up).
const glm::vec2 kMainDir = glm::normalize(glm::vec2(125.0f, -97.2f));

const glm::vec3 kAsphalt{ 1.0f, 1.0f, 1.0f };
const glm::vec3 kSandColor{ 1.00f, 0.94f, 0.76f }; // matches Terrain vertex color
const glm::vec3 kDark{ 0.10f, 0.14f, 0.18f };
const glm::vec3 kOuterDark{ 0.14f, 0.19f, 0.23f };
const glm::vec3 kCurb{ 0.76f, 0.80f, 0.83f };
const glm::vec3 kWhite{ 0.97f, 0.98f, 1.00f };

struct RoadStyle
{
    bool dashed = false;
    bool borders = true;
    bool sand = true;
    bool aboveParkGrass = false;
};

struct Corridor
{
    std::vector<glm::vec2> path;
    float halfWidth = 0.0f;
    RoadStyle style;
    int id = 0;
};

struct Apron
{
    glm::vec2 center{ 0.0f };
    float radius = 0.0f;
    bool borders = true;
    bool sand = true;
};

glm::vec2 NorthNormal()
{
    return { kMainDir.y, -kMainDir.x };
}

glm::vec2 PointOnMain(float s)
{
    return kMainDir * s;
}

std::vector<glm::vec2> LinePath(glm::vec2 from, glm::vec2 to, float step = kStep)
{
    const int count = std::max(1, static_cast<int>(std::ceil(glm::length(to - from) / step)));
    std::vector<glm::vec2> path;
    path.reserve(static_cast<std::size_t>(count) + 1);
    for (int i = 0; i <= count; ++i)
    {
        path.push_back(math::Lerp(from, to, static_cast<float>(i) / static_cast<float>(count)));
    }
    return path;
}

std::vector<glm::vec2> CurvePath(const std::vector<glm::vec2>& waypoints, float step = kStep)
{
    std::vector<glm::vec2> path;
    for (std::size_t i = 0; i + 1 < waypoints.size(); ++i)
    {
        const std::vector<glm::vec2> segment = LinePath(waypoints[i], waypoints[i + 1], step);
        if (i > 0)
        {
            path.insert(path.end(), segment.begin() + 1, segment.end());
        }
        else
        {
            path.insert(path.end(), segment.begin(), segment.end());
        }
    }
    return path;
}

// Distance from a 2D point to a polyline (used to find where roads merge).
float DistanceToPath(const glm::vec2& p, const std::vector<glm::vec2>& path)
{
    float best = 1.0e9f;
    for (std::size_t i = 0; i + 1 < path.size(); ++i)
    {
        const glm::vec2 a = path[i];
        const glm::vec2 ab = path[i + 1] - a;
        const float lenSq = glm::dot(ab, ab);
        const float t = lenSq > 1.0e-6f
            ? math::Clamp(glm::dot(p - a, ab) / lenSq, 0.0f, 1.0f)
            : 0.0f;
        best = std::min(best, glm::length(p - (a + ab * t)));
    }
    return best;
}

// Flat quad with guaranteed +Y winding and continuous world-space UVs.
// uvTile <= 0 leaves UVs at zero for untextured marking/curb materials.
void AppendGroundQuad(geometry::MeshData& mesh,
                      glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 d,
                      float y, const glm::vec3& color, float uvTile = 0.0f)
{
    const float crossY = (b.y - a.y) * (c.x - a.x) - (b.x - a.x) * (c.y - a.y);
    if (crossY < 0.0f)
    {
        std::swap(b, d);
    }
    const float inv = uvTile > 0.0f ? 1.0f / uvTile : 0.0f;
    const auto base = static_cast<GLuint>(mesh.vertices.size());
    const glm::vec3 n{ 0.0f, 1.0f, 0.0f };
    mesh.vertices.push_back(oph::Vertex{ { a.x, y, a.y }, n, { a.x * inv, a.y * inv }, color });
    mesh.vertices.push_back(oph::Vertex{ { b.x, y, b.y }, n, { b.x * inv, b.y * inv }, color });
    mesh.vertices.push_back(oph::Vertex{ { c.x, y, c.y }, n, { c.x * inv, c.y * inv }, color });
    mesh.vertices.push_back(oph::Vertex{ { d.x, y, d.y }, n, { d.x * inv, d.y * inv }, color });
    mesh.indices.insert(mesh.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
}

void AppendGroundDisc(geometry::MeshData& mesh, const glm::vec2& center,
                      float radius, int segments, float y,
                      const glm::vec3& color, float uvTile)
{
    const float inv = uvTile > 0.0f ? 1.0f / uvTile : 0.0f;
    const glm::vec3 n{ 0.0f, 1.0f, 0.0f };
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = 6.28318530718f * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = 6.28318530718f * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec2 p0 = center + glm::vec2(std::cos(a0), std::sin(a0)) * radius;
        const glm::vec2 p1 = center + glm::vec2(std::cos(a1), std::sin(a1)) * radius;
        const auto base = static_cast<GLuint>(mesh.vertices.size());
        mesh.vertices.push_back(oph::Vertex{ { center.x, y, center.y }, n, { center.x * inv, center.y * inv }, color });
        mesh.vertices.push_back(oph::Vertex{ { p1.x, y, p1.y }, n, { p1.x * inv, p1.y * inv }, color });
        mesh.vertices.push_back(oph::Vertex{ { p0.x, y, p0.y }, n, { p0.x * inv, p0.y * inv }, color });
        mesh.indices.insert(mesh.indices.end(), { base, base + 1, base + 2 });
    }
}

// One border strip along a straight segment, offset laterally from the road axis.
void AppendBorderStrip(geometry::MeshData& mesh, const glm::vec2& p0, const glm::vec2& p1,
                       const glm::vec2& right, float offset, float width,
                       const glm::vec3& color, float y)
{
    const float inner = offset - width * 0.5f;
    const float outer = offset + width * 0.5f;
    AppendGroundQuad(mesh,
                     p0 + right * inner, p0 + right * outer,
                     p1 + right * outer, p1 + right * inner,
                     y, color);
}

// Zebra crosswalk: solid white bars parallel to traffic, spaced across the road.
void AppendCrosswalk(geometry::MeshData& markings, const Terrain& terrain,
                     const glm::vec2& center, const glm::vec2& dir, float roadWidth)
{
    const glm::vec2 forward = glm::normalize(dir);
    const glm::vec2 right{ -forward.y, forward.x };
    constexpr float kBarLength = 3.2f;
    constexpr float kBarWidth  = 0.72f;
    constexpr float kSpacing   = 1.55f;
    const int count = std::max(1, static_cast<int>(std::floor((roadWidth - 1.0f) / kSpacing)));
    const float total = static_cast<float>(count - 1) * kSpacing;

    for (int i = 0; i < count; ++i)
    {
        const float across = -total * 0.5f + kSpacing * static_cast<float>(i);
        const glm::vec2 c = center + right * across;
        const glm::vec2 a = c - forward * (kBarLength * 0.5f) - right * (kBarWidth * 0.5f);
        const glm::vec2 b = c + forward * (kBarLength * 0.5f) - right * (kBarWidth * 0.5f);
        const glm::vec2 d = c - forward * (kBarLength * 0.5f) + right * (kBarWidth * 0.5f);
        const glm::vec2 e = c + forward * (kBarLength * 0.5f) + right * (kBarWidth * 0.5f);
        AppendGroundQuad(markings, a, d, e, b,
                         terrain.HeightAt(c.x, c.y) + kMarkingY, kWhite);
    }
}

class RoadNetwork
{
public:
    int AddCorridor(const std::vector<glm::vec2>& path, float width, const RoadStyle& style)
    {
        Corridor c;
        c.path = path;
        c.halfWidth = width * 0.5f;
        c.style = style;
        c.id = static_cast<int>(corridors_.size());
        corridors_.push_back(std::move(c));
        return c.id;
    }

    void AddApron(const glm::vec2& center, float radius, bool borders = true, bool sand = true)
    {
        aprons_.push_back({ center, radius, borders, sand });
    }

    const std::vector<Corridor>& Corridors() const { return corridors_; }
    const std::vector<Apron>& Aprons() const { return aprons_; }

    // Directions from which a corridor enters a given apron (used to break the
    // rim of end-cap aprons without erasing the outer curve).
    std::vector<glm::vec2> Approaches(const glm::vec2& center, float radius) const
    {
        std::vector<glm::vec2> dirs;
        for (const Corridor& c : corridors_)
        {
            if (c.path.size() < 2)
            {
                continue;
            }
            const glm::vec2 ends[] = { c.path.front(), c.path.back() };
            const glm::vec2 inners[] = { c.path[1], c.path[c.path.size() - 2] };
            for (int i = 0; i < 2; ++i)
            {
                if (glm::length(ends[i] - center) <= radius + 1.0f)
                {
                    const glm::vec2 approach = ends[i] - inners[i];
                    if (glm::length(approach) > 1.0e-4f)
                    {
                        dirs.push_back(glm::normalize(approach));
                    }
                }
            }
        }
        return dirs;
    }

    bool InAnyCorridor(const glm::vec2& p, float margin) const
    {
        for (const Corridor& c : corridors_)
        {
            if (DistanceToPath(p, c.path) < c.halfWidth + margin)
            {
                return true;
            }
        }
        return false;
    }

    // True when a point falls inside another road or apron, i.e. a junction
    // where curbs, outlines and centerline dashes must stop cleanly.
    bool InJunction(const glm::vec2& p, int ignoreCorridor,
                    float corridorMargin, float apronMargin) const
    {
        for (const Corridor& c : corridors_)
        {
            if (c.id != ignoreCorridor && DistanceToPath(p, c.path) < c.halfWidth + corridorMargin)
            {
                return true;
            }
        }
        for (const Apron& a : aprons_)
        {
            if (glm::length(p - a.center) < a.radius + apronMargin)
            {
                return true;
            }
        }
        return false;
    }

private:
    std::vector<Corridor> corridors_;
    std::vector<Apron> aprons_;
};

void AppendDashes(geometry::MeshData& markings, const Terrain& terrain,
                  const RoadNetwork& network, const Corridor& corridor)
{
    constexpr float kCycle = 7.0f;
    constexpr float kDash  = 2.8f;
    constexpr float kWidth = 0.26f;
    const float yLift = corridor.style.aboveParkGrass ? 0.16f : 0.0f;

    float traveled = 0.0f;
    for (std::size_t i = 0; i + 1 < corridor.path.size(); ++i)
    {
        const glm::vec2 a = corridor.path[i];
        const glm::vec2 b = corridor.path[i + 1];
        const float len = glm::length(b - a);
        if (len < 1.0e-4f)
        {
            continue;
        }
        const float phase = std::fmod(traveled, kCycle);
        if (phase < kDash)
        {
            const float dashLeft = kDash - phase;
            const float dashLen = std::min(len, dashLeft);
            const glm::vec2 start = a;
            const glm::vec2 end = a + (b - a) * (dashLen / len);
            // Keep centerlines clear of intersections and crosswalks.
            if (!network.InJunction((start + end) * 0.5f, corridor.id, 1.2f, 1.0f))
            {
                const glm::vec2 dir = (b - a) / len;
                const glm::vec2 right{ -dir.y, dir.x };
                AppendGroundQuad(markings,
                                 start - right * (kWidth * 0.5f), start + right * (kWidth * 0.5f),
                                 end + right * (kWidth * 0.5f), end - right * (kWidth * 0.5f),
                                 terrain.HeightAt((start.x + end.x) * 0.5f,
                                                  (start.y + end.y) * 0.5f) + kMarkingY + yLift,
                                 kWhite);
            }
        }
        traveled += len;
    }
}

void AppendRoadBorders(geometry::MeshData& markings, const Terrain& terrain,
                       const RoadNetwork& network, const Corridor& corridor)
{
    const float hw = corridor.halfWidth;
    const float yLift = corridor.style.aboveParkGrass ? 0.16f : 0.0f;
    for (int side = -1; side <= 1; side += 2)
    {
        for (std::size_t i = 0; i + 1 < corridor.path.size(); ++i)
        {
            const glm::vec2 p0 = corridor.path[i];
            const glm::vec2 p1 = corridor.path[i + 1];
            const glm::vec2 delta = p1 - p0;
            const float len = glm::length(delta);
            if (len < 1.0e-4f)
            {
                continue;
            }
            const glm::vec2 dir = delta / len;
            const glm::vec2 right{ -dir.y, dir.x };
            const glm::vec2 mid = (p0 + p1) * 0.5f + right * (side * (hw + kBorderOuter * 0.5f));
            if (network.InJunction(mid, corridor.id, 0.05f, 0.80f))
            {
                continue;
            }
            const float s = static_cast<float>(side);
            const float y = terrain.HeightAt(mid.x, mid.y) + kBorderY + yLift;
            AppendBorderStrip(markings, p0, p1, right, s * (hw - 0.02f), kDarkWidth, kDark, y);
            AppendBorderStrip(markings, p0, p1, right, s * (hw + 0.08f + kCurbWidth * 0.5f),
                              kCurbWidth, kCurb, y);
            AppendBorderStrip(markings, p0, p1, right,
                              s * (hw + 0.08f + kCurbWidth + kOuterWidth * 0.5f),
                              kOuterWidth, kOuterDark, y);
        }
    }
}

void AppendApronBorders(geometry::MeshData& markings, const Terrain& terrain,
                        const RoadNetwork& network, const Apron& apron)
{
    constexpr int kSegments = 64;
    const std::vector<glm::vec2> approaches = network.Approaches(apron.center, apron.radius);
    for (int i = 0; i < kSegments; ++i)
    {
        const float a0 = 6.28318530718f * static_cast<float>(i) / static_cast<float>(kSegments);
        const float a1 = 6.28318530718f * static_cast<float>(i + 1) / static_cast<float>(kSegments);
        const glm::vec2 d0{ std::cos(a0), std::sin(a0) };
        const glm::vec2 d1{ std::cos(a1), std::sin(a1) };
        const glm::vec2 mid = apron.center + (d0 + d1) * (0.5f * (apron.radius + 0.37f));
        // Break the rim where a connecting road joins the apron.
        if (network.InAnyCorridor(mid, 0.05f))
        {
            continue;
        }
        const glm::vec2 radial = glm::normalize(d0 + d1);
        bool facesApproach = false;
        for (const glm::vec2& approach : approaches)
        {
            if (glm::dot(radial, approach) < -0.45f)
            {
                facesApproach = true;
                break;
            }
        }
        if (facesApproach)
        {
            continue;
        }
        const float y = terrain.HeightAt(mid.x, mid.y) + kBorderY;
        AppendGroundQuad(markings,
                         apron.center + d0 * (apron.radius - 0.12f),
                         apron.center + d1 * (apron.radius - 0.12f),
                         apron.center + d1 * (apron.radius + 0.08f),
                         apron.center + d0 * (apron.radius + 0.08f),
                         y, kDark);
        AppendGroundQuad(markings,
                         apron.center + d0 * (apron.radius + 0.08f),
                         apron.center + d1 * (apron.radius + 0.08f),
                         apron.center + d1 * (apron.radius + 0.66f),
                         apron.center + d0 * (apron.radius + 0.66f),
                         y, kCurb);
        AppendGroundQuad(markings,
                         apron.center + d0 * (apron.radius + 0.66f),
                         apron.center + d1 * (apron.radius + 0.66f),
                         apron.center + d1 * (apron.radius + kBorderOuter),
                         apron.center + d0 * (apron.radius + kBorderOuter),
                         y, kOuterDark);
    }
}

// Ground-level sand strips lapping slightly over the outer road border. Their
// texture and UVs match the seabed exactly, so only the small overlap with the
// border is visible and the surrounding sand blends seamlessly into the floor.
void AppendRoadSand(geometry::MeshData& sand, const Terrain& terrain,
                    const RoadNetwork& network, const Corridor& corridor, int seed)
{
    const float hw = corridor.halfWidth;
    for (int side = -1; side <= 1; side += 2)
    {
        for (std::size_t i = 0; i + 1 < corridor.path.size(); ++i)
        {
            const glm::vec2 p0 = corridor.path[i];
            const glm::vec2 p1 = corridor.path[i + 1];
            const glm::vec2 delta = p1 - p0;
            const float len = glm::length(delta);
            if (len < 1.0e-4f)
            {
                continue;
            }
            const glm::vec2 dir = delta / len;
            const glm::vec2 right{ -dir.y, dir.x };
            const glm::vec2 mid = (p0 + p1) * 0.5f + right * (side * (hw + kBorderOuter * 0.5f));
            if (network.InJunction(mid, corridor.id, 0.10f, 0.85f))
            {
                continue;
            }
            const float s = static_cast<float>(side);
            const float overlap0 = 0.08f + 0.24f * math::Hash2(static_cast<int>(i), side + 2, seed);
            const float overlap1 = 0.08f + 0.24f * math::Hash2(static_cast<int>(i + 1), side + 2, seed);
            const float out0 = 1.4f + 1.8f * math::Hash2(static_cast<int>(i), side + 11, seed);
            const float out1 = 1.4f + 1.8f * math::Hash2(static_cast<int>(i + 1), side + 11, seed);
            const float inner0 = s * (hw + kBorderOuter - overlap0);
            const float inner1 = s * (hw + kBorderOuter - overlap1);
            const float outer0 = s * (hw + kBorderOuter + out0);
            const float outer1 = s * (hw + kBorderOuter + out1);
            AppendGroundQuad(sand,
                             p0 + right * inner0, p0 + right * outer0,
                             p1 + right * outer1, p1 + right * inner1,
                             terrain.HeightAt(mid.x, mid.y) + kSandY, kSandColor, kUvTile);
        }
    }
}

void AppendApronSand(geometry::MeshData& sand, const Terrain& terrain,
                     const RoadNetwork& network, const Apron& apron, int seed)
{
    constexpr int kSegments = 64;
    for (int i = 0; i < kSegments; ++i)
    {
        const float a0 = 6.28318530718f * static_cast<float>(i) / static_cast<float>(kSegments);
        const float a1 = 6.28318530718f * static_cast<float>(i + 1) / static_cast<float>(kSegments);
        const glm::vec2 d0{ std::cos(a0), std::sin(a0) };
        const glm::vec2 d1{ std::cos(a1), std::sin(a1) };
        const glm::vec2 mid = apron.center + (d0 + d1) * (0.5f * (apron.radius + 0.37f));
        if (network.InAnyCorridor(mid, 0.10f))
        {
            continue;
        }
        const float in0 = apron.radius + kBorderOuter - (0.08f + 0.24f * math::Hash2(i, 1, seed));
        const float in1 = apron.radius + kBorderOuter - (0.08f + 0.24f * math::Hash2(i + 1, 1, seed));
        const float out0 = apron.radius + kBorderOuter + (1.4f + 1.8f * math::Hash2(i, 2, seed));
        const float out1 = apron.radius + kBorderOuter + (1.4f + 1.8f * math::Hash2(i + 1, 2, seed));
        AppendGroundQuad(sand,
                         apron.center + d0 * in0, apron.center + d0 * out0,
                         apron.center + d1 * out1, apron.center + d1 * in1,
                         terrain.HeightAt(mid.x, mid.y) + kSandY, kSandColor, kUvTile);
    }
}
} // namespace

Roads::Roads(const Terrain& terrain)
{
    geometry::MeshData pavement;
    geometry::MeshData markings;
    geometry::MeshData sand;
    RoadNetwork network;

    const glm::vec2 north = NorthNormal();
    const glm::vec2 swJunction = PointOnMain(-120.0f);
    const glm::vec2 parkJunction = PointOnMain(72.0f);
    const glm::vec2 harborPlaza{ 78.0f, 78.0f };
    const glm::vec2 harborJunction{ 105.0f, 122.0f };

    const RoadStyle mainStyle{ true, true, true, false };
    const RoadStyle localStyle{ false, true, true, false };
    const RoadStyle pierStyle{ false, true, false, false };
    const RoadStyle parkEntryStyle{ false, true, false, true };

    // 1. Main Road: diagonal SW -> NE through the central plaza, running from
    //    the Zone 2 side street to the Zone 3 park entrance.
    network.AddCorridor(LinePath(swJunction, parkJunction), 12.0f, mainStyle);

    // 2. Northern spur: from the central plaza to the Rocket Launch Pad.
    network.AddCorridor(LinePath({ 0.0f, 0.0f }, { 0.0f, -136.0f }), 9.0f, mainStyle);
    network.AddApron({ 0.0f, -136.0f }, 16.0f);

    // 3. Southern branch: from the plaza southeast to the Marine Harbor plaza.
    network.AddCorridor(LinePath({ 0.0f, 0.0f }, harborPlaza), 10.0f, mainStyle);
    network.AddApron(harborPlaza, 13.0f);

    // 4. Zone 1 Residential: two forks off Main Road -> two roundabouts linked
    //    by a road, 4 short spurs per circle, and small access roads from each
    //    of the three courtyard houses straight to Main Road.
    struct CircleSpec
    {
        float s;
        float forkDepth;
        float forkWidth;
        float circleRadius;
        float spurLength;
        float spurWidth;
        float apronRadius;
        float angleOffsetRad;
    };

    const CircleSpec circles[] = {
        { -92.0f, 34.0f, 7.5f,  9.2f, 14.0f, 5.0f, 3.0f, -0.24f },
        { -12.0f, 36.0f, 8.0f, 10.5f, 17.0f, 5.5f, 3.5f,  0.12f },
    };

    std::vector<glm::vec2> circleCenters;
    std::vector<glm::vec2> zone1Crosswalks;
    circleCenters.reserve(std::size(circles));
    zone1Crosswalks.reserve(std::size(circles));

    const float northYaw = std::atan2(north.y, north.x);

    for (const CircleSpec& c : circles)
    {
        const glm::vec2 mouth = PointOnMain(c.s);
        const glm::vec2 center = mouth + north * c.forkDepth;

        network.AddCorridor(LinePath(mouth, center), c.forkWidth, localStyle);
        network.AddApron(center, c.circleRadius);

        // Four short radial spurs around each circle for individual houses.
        const float spurAngles[4] = {
            northYaw + c.angleOffsetRad - 1.15f,
            northYaw + c.angleOffsetRad - 0.38f,
            northYaw + c.angleOffsetRad + 0.38f,
            northYaw + c.angleOffsetRad + 1.15f,
        };

        for (float ang : spurAngles)
        {
            const glm::vec2 dir{ std::cos(ang), std::sin(ang) };
            const glm::vec2 start = center + dir * (c.circleRadius - 1.2f);
            const glm::vec2 end = center + dir * (c.circleRadius + c.spurLength);
            network.AddCorridor(LinePath(start, end), c.spurWidth, localStyle);
            network.AddApron(end, c.apronRadius);
        }

        circleCenters.push_back(center);
        zone1Crosswalks.push_back(mouth);
    }

    // Connect the two circles via a residential road.
    for (std::size_t i = 0; i + 1 < circleCenters.size(); ++i)
    {
        network.AddCorridor(LinePath(circleCenters[i], circleCenters[i + 1]), 7.0f, localStyle);
    }

    // Small roads from each of the three main houses' doors straight to Main Road.
    const glm::vec2 leftMouth = PointOnMain(circles[0].s);
    const glm::vec2 rightMouth = PointOnMain(circles[1].s);
    constexpr float mainScale = 0.62f;

    struct HouseRoadSpec
    {
        float frac;
        float depth;
        float doorDist;
    };

    const HouseRoadSpec houseRoads[3] = {
        { 0.21f, 17.5f, 7.8f * mainScale }, // Pineapple
        { 0.50f, 18.0f, 6.9f * mainScale }, // Tiki
        { 0.79f, 17.5f, 9.0f * mainScale }, // Rock
    };

    const RoadStyle doorRoadStyle{ false, false, true, false };
    for (const HouseRoadSpec& h : houseRoads)
    {
        const glm::vec2 roadTap = math::Lerp(leftMouth, rightMouth, h.frac);
        const glm::vec2 houseAnchor = roadTap + north * h.depth;
        const glm::vec2 doorXZ = houseAnchor - north * h.doorDist;
        network.AddCorridor(LinePath(roadTap, doorXZ), 2.2f, doorRoadStyle);
    }

    // 5. Zone 2: side street between the Krusty Krab and the Chum Bucket.
    network.AddCorridor(LinePath(swJunction, { swJunction.x, 122.0f }), 7.0f, mainStyle);

// Park entrance road from Main Road into the playground edge, branching
    // cleanly away from the crosswalk and walking above the grass pad.
   const glm::vec2 parkEntryStart = PointOnMain(-80.0f);
    const glm::vec2 parkEntryMid   = PointOnMain(-80.0f);
    const glm::vec2 parkEntryEnd{-28.0f, 60.0f};
    network.AddCorridor(CurvePath({
        parkEntryStart,
        parkEntryMid,
        parkEntryEnd
    }), 7.5f, parkEntryStyle);

    // 6. Southern edge road / boardwalk past the vendor stalls into the harbor,
    //    and the connector up to the harbor plaza.
    network.AddCorridor(LinePath({ swJunction.x, 122.0f }, harborJunction), 7.0f, mainStyle);
    network.AddCorridor(LinePath(harborPlaza, harborJunction), 8.0f, mainStyle);
    network.AddApron(harborJunction, 9.0f);

    // Pier & dock deck extending SE from the boardwalk into the water, with a
    // rounded terminal platform so the deck ends cleanly instead of a cut-off.
    const glm::vec2 pierEnd{ 140.0f, 152.0f };
    network.AddCorridor(LinePath(harborJunction, pierEnd), 6.5f, pierStyle);
    network.AddApron(pierEnd, 3.25f, true, false);

    // Spur to the lighthouse outcrop at the far eastern point.
    network.AddCorridor(LinePath(harborJunction, { 140.0f, 108.0f }), 4.5f, localStyle);
    network.AddApron({ 140.0f, 108.0f }, 5.5f);

    // 7. Zone 3: park entrance right off the main road, curving east through
    //    the coral arches toward the rides at the far eastern side.
    const std::vector<glm::vec2> parkPath = CurvePath({
        parkJunction, { 72.0f, -52.0f }, { 90.0f, -58.0f },
        { 110.0f, -54.0f }, { 130.0f, -62.0f }
    });
    network.AddCorridor(parkPath, 5.5f, localStyle);
    network.AddApron({ 130.0f, -62.0f }, 8.0f);

    // Pass 1: one continuous asphalt surface at a single height so all
    // intersections merge with no seams or z-fighting.
    for (const Corridor& c : network.Corridors())
    {
        const float yLift = c.style.aboveParkGrass ? 0.22f : 0.0f;
        for (std::size_t i = 0; i + 1 < c.path.size(); ++i)
        {
            const glm::vec2 p0 = c.path[i];
            const glm::vec2 p1 = c.path[i + 1];
            const glm::vec2 delta = p1 - p0;
            const float len = glm::length(delta);
            if (len < 1.0e-4f)
            {
                continue;
            }
            const glm::vec2 right{ -delta.y / len, delta.x / len };
            AppendGroundQuad(pavement,
                             p0 - right * c.halfWidth, p0 + right * c.halfWidth,
                             p1 + right * c.halfWidth, p1 - right * c.halfWidth,
                             terrain.HeightAt((p0.x + p1.x) * 0.5f,
                                              (p0.y + p1.y) * 0.5f) + kPavementY + yLift,
                             kAsphalt, kUvTile);
        }
    }
    for (const Apron& a : network.Aprons())
    {
        AppendGroundDisc(pavement, a.center, a.radius, 64,
                         terrain.HeightAt(a.center.x, a.center.y) + kPavementY,
                         kAsphalt, kUvTile);
    }

    // Pass 2: dark outlines, light-gray curb strips and outer dark lines,
    // trimmed wherever another corridor or apron joins.
    for (const Corridor& c : network.Corridors())
    {
        if (c.style.borders)
        {
            AppendRoadBorders(markings, terrain, network, c);
        }
    }
    for (const Apron& a : network.Aprons())
    {
        if (a.borders)
        {
            AppendApronBorders(markings, terrain, network, a);
        }
    }

    // Pass 3: off-white dashed centerlines, also trimmed at intersections.
    for (const Corridor& c : network.Corridors())
    {
        if (c.style.dashed)
        {
            AppendDashes(markings, terrain, network, c);
        }
    }

    // Pass 4: solid white zebra crosswalks.
    for (const glm::vec2& mouth : zone1Crosswalks)
    {
        AppendCrosswalk(markings, terrain, mouth, kMainDir, 12.0f);
    }
    AppendCrosswalk(markings, terrain, { swJunction.x, 98.0f }, glm::vec2(0.0f, 1.0f), 7.0f);
    AppendCrosswalk(markings, terrain, { 88.0f, 122.0f }, glm::vec2(1.0f, 0.0f), 7.0f);
    AppendCrosswalk(markings, terrain, { 62.0f, 62.0f }, glm::vec2(1.0f, 1.0f), 10.0f);
    AppendCrosswalk(markings, terrain, { 91.5f, 100.0f }, harborJunction - harborPlaza, 8.0f);

    // Pass 5: ground-level sand lapping over the outer edge of the border.
    int seed = 101;
    for (const Corridor& c : network.Corridors())
    {
        if (c.style.sand)
        {
            AppendRoadSand(sand, terrain, network, c, seed);
            seed += 37;
        }
    }
    for (const Apron& a : network.Aprons())
    {
        if (a.sand)
        {
            AppendApronSand(sand, terrain, network, a, seed);
            seed += 37;
        }
    }

    pavement_ = std::make_unique<SceneObject>(std::move(pavement), materials::Road(),
                                              glm::vec3(0.0f), "City Road Pavement");
    Material markingMaterial = materials::Flat(glm::vec3(1.0f), 14.0f, 0.0f);
    markingMaterial.receivesCaustics = false;
    markings_ = std::make_unique<SceneObject>(std::move(markings), markingMaterial,
                                              glm::vec3(0.0f), "Road Markings and Curbs");
    Material sandMaterial = materials::Sand();
    sandMaterial.receivesCaustics = true;
    sandEdges_ = std::make_unique<SceneObject>(std::move(sand), sandMaterial,
                                               glm::vec3(0.0f), "Sand Edge Drifts");
}
} // namespace bb