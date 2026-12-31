#include <bb/Geometry.h>
#include <bb/MathUtils.h>

#include <algorithm>
#include <cmath>

namespace bb::geometry
{
namespace
{
std::uint32_t PushVertex(MeshData& mesh, const glm::vec3& position,
                         const glm::vec3& normal, const glm::vec2& uv,
                         const glm::vec3& color)
{
    const auto index = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back(oph::Vertex{ position, normal, uv, color });
    return index;
}

void PushTri(MeshData& mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c)
{
    mesh.indices.insert(mesh.indices.end(), { a, b, c });
}
} // namespace

void AppendFace(MeshData& mesh,
                const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color, const glm::vec2& uvScale)
{
    const glm::vec3 n = glm::normalize(normal);
    const float width = glm::length(b - a);
    const float height = glm::length(d - a);
    const std::uint32_t base = PushVertex(mesh, a, n, { 0.0f, 0.0f }, color);
    PushVertex(mesh, b, n, { width * uvScale.x, 0.0f }, color);
    PushVertex(mesh, c, n, { width * uvScale.x, height * uvScale.y }, color);
    PushVertex(mesh, d, n, { 0.0f, height * uvScale.y }, color);
    PushTri(mesh, base, base + 1, base + 2);
    PushTri(mesh, base, base + 2, base + 3);
}

void AppendQuad(MeshData& mesh,
                const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color, const glm::vec2& uvScale)
{
    AppendFace(mesh, a, b, c, d, normal, color, uvScale);
}

void AppendBox(MeshData& mesh, const glm::vec3& min, const glm::vec3& max,
               const glm::vec3& color, float uvTileSize)
{
    const float invTile = uvTileSize > 0.0001f ? 1.0f / uvTileSize : 1.0f;
    const glm::vec2 uv{ invTile, invTile };
    const glm::vec3 a{ min.x, min.y, min.z };
    const glm::vec3 b{ max.x, min.y, min.z };
    const glm::vec3 c{ max.x, max.y, min.z };
    const glm::vec3 d{ min.x, max.y, min.z };
    const glm::vec3 e{ min.x, min.y, max.z };
    const glm::vec3 f{ max.x, min.y, max.z };
    const glm::vec3 g{ max.x, max.y, max.z };
    const glm::vec3 h{ min.x, max.y, max.z };

    // Counter-clockwise when seen from outside.
    AppendFace(mesh, e, f, g, h, { 0.0f, 0.0f, 1.0f }, color, uv);  // front (+Z)
    AppendFace(mesh, b, a, d, c, { 0.0f, 0.0f, -1.0f }, color, uv); // back  (-Z)
    AppendFace(mesh, f, b, c, g, { 1.0f, 0.0f, 0.0f }, color, uv);  // right (+X)
    AppendFace(mesh, a, e, h, d, { -1.0f, 0.0f, 0.0f }, color, uv); // left  (-X)
    AppendFace(mesh, h, g, c, d, { 0.0f, 1.0f, 0.0f }, color, uv);  // top   (+Y)
    AppendFace(mesh, a, b, f, e, { 0.0f, -1.0f, 0.0f }, color, uv); // bottom(-Y)
}

void AppendEllipsoid(MeshData& mesh, const glm::vec3& center, const glm::vec3& radii,
                     int rings, int sectors, const glm::vec3& color)
{
    rings = std::max(2, rings);
    sectors = std::max(3, sectors);

    auto pointAt = [&](int ring, int sector) -> glm::vec3
    {
        const float phi = 3.14159265359f * static_cast<float>(ring) / static_cast<float>(rings);
        const float theta = 6.28318530718f * static_cast<float>(sector) / static_cast<float>(sectors);
        const glm::vec3 unit{ std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta) };
        return center + unit * radii;
    };

    std::vector<std::uint32_t> grid;
    for (int r = 0; r <= rings; ++r)
    {
        for (int s = 0; s <= sectors; ++s)
        {
            const glm::vec3 pos = pointAt(r, s);
            const glm::vec3 normal = glm::normalize((pos - center) / radii);
            const glm::vec2 uv{ static_cast<float>(s) / sectors, static_cast<float>(r) / rings };
            grid.push_back(PushVertex(mesh, pos, normal, uv, color));
        }
    }

    const int stride = sectors + 1;
    for (int r = 0; r < rings; ++r)
    {
        for (int s = 0; s < sectors; ++s)
        {
            const std::uint32_t i0 = grid[static_cast<std::size_t>(r * stride + s)];
            const std::uint32_t i1 = grid[static_cast<std::size_t>((r + 1) * stride + s)];
            const std::uint32_t i2 = grid[static_cast<std::size_t>((r + 1) * stride + s + 1)];
            const std::uint32_t i3 = grid[static_cast<std::size_t>(r * stride + s + 1)];
            if (r != 0)
            {
                PushTri(mesh, i0, i3, i1);
            }
            if (r != rings - 1)
            {
                PushTri(mesh, i1, i3, i2);
            }
        }
    }
}

void AppendSphere(MeshData& mesh, const glm::vec3& center, float radius,
                  int rings, int sectors, const glm::vec3& color)
{
    AppendEllipsoid(mesh, center, { radius, radius, radius }, rings, sectors, color);
}

void AppendCylinder(MeshData& mesh, const glm::vec3& center, float bottomRadius,
                    float topRadius, float height, int sectors, const glm::vec3& color,
                    bool capBottom, bool capTop)
{
    sectors = std::max(3, sectors);
    const float yBottom = center.y - height * 0.5f;
    const float yTop = center.y + height * 0.5f;
    const float slope = (bottomRadius - topRadius) / std::max(height, 0.0001f);
    std::vector<std::uint32_t> bottomRing;
    std::vector<std::uint32_t> topRing;

    for (int s = 0; s <= sectors; ++s)
    {
        const float angle = 6.28318530718f * static_cast<float>(s) / static_cast<float>(sectors);
        const float ca = std::cos(angle);
        const float sa = std::sin(angle);
        const glm::vec3 normal = glm::normalize(glm::vec3(ca, slope, sa));
        const float u = static_cast<float>(s) / static_cast<float>(sectors);
        bottomRing.push_back(PushVertex(mesh, { center.x + ca * bottomRadius, yBottom, center.z + sa * bottomRadius },
                                        normal, { u, 0.0f }, color));
        topRing.push_back(PushVertex(mesh, { center.x + ca * topRadius, yTop, center.z + sa * topRadius },
                                     normal, { u, height * 0.25f }, color));
    }

    for (int s = 0; s < sectors; ++s)
    {
        const std::uint32_t b0 = bottomRing[static_cast<std::size_t>(s)];
        const std::uint32_t b1 = bottomRing[static_cast<std::size_t>(s + 1)];
        const std::uint32_t t0 = topRing[static_cast<std::size_t>(s)];
        const std::uint32_t t1 = topRing[static_cast<std::size_t>(s + 1)];
        PushTri(mesh, b0, t0, b1);
        PushTri(mesh, b1, t0, t1);
    }

    if (capBottom && bottomRadius > 0.0001f)
    {
        const std::uint32_t mid = PushVertex(mesh, { center.x, yBottom, center.z },
                                             { 0.0f, -1.0f, 0.0f }, { 0.5f, 0.5f }, color);
        for (int s = 0; s <= sectors; ++s)
        {
            const float angle = 6.28318530718f * static_cast<float>(s) / static_cast<float>(sectors);
            const glm::vec2 uv{ 0.5f + 0.5f * std::cos(angle), 0.5f + 0.5f * std::sin(angle) };
            bottomRing[static_cast<std::size_t>(s)] = PushVertex(
                mesh, { center.x + std::cos(angle) * bottomRadius, yBottom, center.z + std::sin(angle) * bottomRadius },
                { 0.0f, -1.0f, 0.0f }, uv, color);
        }
        for (int s = 0; s < sectors; ++s)
        {
            PushTri(mesh, mid, bottomRing[static_cast<std::size_t>(s)], bottomRing[static_cast<std::size_t>(s + 1)]);
        }
    }

    if (capTop && topRadius > 0.0001f)
    {
        const std::uint32_t mid = PushVertex(mesh, { center.x, yTop, center.z },
                                             { 0.0f, 1.0f, 0.0f }, { 0.5f, 0.5f }, color);
        for (int s = 0; s <= sectors; ++s)
        {
            const float angle = 6.28318530718f * static_cast<float>(s) / static_cast<float>(sectors);
            const glm::vec2 uv{ 0.5f + 0.5f * std::cos(angle), 0.5f + 0.5f * std::sin(angle) };
            topRing[static_cast<std::size_t>(s)] = PushVertex(
                mesh, { center.x + std::cos(angle) * topRadius, yTop, center.z + std::sin(angle) * topRadius },
                { 0.0f, 1.0f, 0.0f }, uv, color);
        }
        for (int s = 0; s < sectors; ++s)
        {
            PushTri(mesh, mid, topRing[static_cast<std::size_t>(s + 1)], topRing[static_cast<std::size_t>(s)]);
        }
    }
}

void AppendCone(MeshData& mesh, const glm::vec3& center, float radius,
                float height, int sectors, const glm::vec3& color)
{
    AppendCylinder(mesh, center, radius, 0.0f, height, sectors, color, true, false);
}

void AppendTorus(MeshData& mesh, const glm::vec3& center, float majorRadius,
                 float minorRadius, int majorSegments, int minorSegments,
                 const glm::vec3& color)
{
    majorSegments = std::max(3, majorSegments);
    minorSegments = std::max(3, minorSegments);
    std::vector<std::uint32_t> grid;
    for (int i = 0; i <= majorSegments; ++i)
    {
        const float u = 6.28318530718f * static_cast<float>(i) / static_cast<float>(majorSegments);
        const float cu = std::cos(u), su = std::sin(u);
        for (int j = 0; j <= minorSegments; ++j)
        {
            const float v = 6.28318530718f * static_cast<float>(j) / static_cast<float>(minorSegments);
            const float cv = std::cos(v), sv = std::sin(v);
            const glm::vec3 normal{ cu * cv, sv, su * cv };
            const glm::vec3 pos = center + glm::vec3(cu * (majorRadius + minorRadius * cv),
                                                     minorRadius * sv,
                                                     su * (majorRadius + minorRadius * cv));
            grid.push_back(PushVertex(mesh, pos, normal,
                                      { static_cast<float>(i) / majorSegments, static_cast<float>(j) / minorSegments },
                                      color));
        }
    }
    const int stride = minorSegments + 1;
    for (int i = 0; i < majorSegments; ++i)
    {
        for (int j = 0; j < minorSegments; ++j)
        {
            const std::uint32_t a = grid[static_cast<std::size_t>(i * stride + j)];
            const std::uint32_t b = grid[static_cast<std::size_t>((i + 1) * stride + j)];
            const std::uint32_t c = grid[static_cast<std::size_t>((i + 1) * stride + j + 1)];
            const std::uint32_t d = grid[static_cast<std::size_t>(i * stride + j + 1)];
            PushTri(mesh, a, c, b);
            PushTri(mesh, a, d, c);
        }
    }
}

void AppendRock(MeshData& mesh, const glm::vec3& center, const glm::vec3& radii,
                int seed, const glm::vec3& color)
{
    constexpr int kRings = 10;
    constexpr int kSectors = 14;
    std::vector<std::uint32_t> grid;
    for (int r = 0; r <= kRings; ++r)
    {
        const float phi = 3.14159265359f * static_cast<float>(r) / static_cast<float>(kRings);
        for (int s = 0; s <= kSectors; ++s)
        {
            const float theta = 6.28318530718f * static_cast<float>(s) / static_cast<float>(kSectors);
            const glm::vec3 unit{ std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta) };
            const float n = 0.72f + 0.48f * math::Fbm(unit.x * 2.0f + 3.0f, unit.z * 2.0f + unit.y, 4, 3, seed);
            const glm::vec3 displaced = unit * radii * n;
            const glm::vec3 normal = glm::normalize((unit + displaced / glm::max(radii, glm::vec3(0.01f))) * 0.5f);
            grid.push_back(PushVertex(mesh, center + displaced, normal,
                                      { static_cast<float>(s) / kSectors, static_cast<float>(r) / kRings }, color));
        }
    }
    const int stride = kSectors + 1;
    for (int r = 0; r < kRings; ++r)
    {
        for (int s = 0; s < kSectors; ++s)
        {
            const std::uint32_t i0 = grid[static_cast<std::size_t>(r * stride + s)];
            const std::uint32_t i1 = grid[static_cast<std::size_t>((r + 1) * stride + s)];
            const std::uint32_t i2 = grid[static_cast<std::size_t>((r + 1) * stride + s + 1)];
            const std::uint32_t i3 = grid[static_cast<std::size_t>(r * stride + s + 1)];
            if (r != 0) PushTri(mesh, i0, i3, i1);
            if (r != kRings - 1) PushTri(mesh, i1, i3, i2);
        }
    }
}

MeshData MakeBox(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color)
{
    MeshData mesh;
    AppendBox(mesh, min, max, color);
    return mesh;
}

MeshData MakeSphere(const glm::vec3& center, float radius, const glm::vec3& color)
{
    MeshData mesh;
    AppendSphere(mesh, center, radius, 12, 18, color);
    return mesh;
}

MeshData MakeCylinder(const glm::vec3& center, float radius, float height, const glm::vec3& color)
{
    MeshData mesh;
    AppendCylinder(mesh, center, radius, radius, height, 16, color);
    return mesh;
}

MeshData MakeRock(const glm::vec3& center, const glm::vec3& radii, int seed, const glm::vec3& color)
{
    MeshData mesh;
    AppendRock(mesh, center, radii, seed, color);
    return mesh;
}

MeshData MakePlane(float halfSize, int divisions, const glm::vec3& color, float uvTileSize)
{
    MeshData mesh;
    divisions = std::max(1, divisions);
    const float step = (2.0f * halfSize) / static_cast<float>(divisions);
    const float invTile = uvTileSize > 0.0001f ? 1.0f / uvTileSize : 1.0f;
    std::vector<std::uint32_t> grid;
    for (int iz = 0; iz <= divisions; ++iz)
    {
        for (int ix = 0; ix <= divisions; ++ix)
        {
            const float x = -halfSize + step * static_cast<float>(ix);
            const float z = -halfSize + step * static_cast<float>(iz);
            grid.push_back(PushVertex(mesh, { x, 0.0f, z }, { 0.0f, 1.0f, 0.0f },
                                      { x * invTile, z * invTile }, color));
        }
    }
    const int stride = divisions + 1;
    for (int iz = 0; iz < divisions; ++iz)
    {
        for (int ix = 0; ix < divisions; ++ix)
        {
            // +Y normal: (a -> c -> b) winding when viewed from above.
            const std::uint32_t a = grid[static_cast<std::size_t>(iz * stride + ix)];
            const std::uint32_t b = grid[static_cast<std::size_t>(iz * stride + ix + 1)];
            const std::uint32_t c = grid[static_cast<std::size_t>((iz + 1) * stride + ix)];
            const std::uint32_t d = grid[static_cast<std::size_t>((iz + 1) * stride + ix + 1)];
            PushTri(mesh, a, c, b);
            PushTri(mesh, b, c, d);
        }
    }
    return mesh;
}
} // namespace bb::geometry
