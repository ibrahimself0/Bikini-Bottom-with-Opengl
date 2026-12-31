#include <bb/Terrain.h>
#include <bb/MathUtils.h>

#include <algorithm>
#include <cmath>

namespace bb
{
namespace
{
constexpr int kGridDivisions = 130;
constexpr float kUvTileSize = 8.0f;
} // namespace

Terrain::Terrain()
{
    object_ = std::make_unique<SceneObject>(BuildMesh(), materials::Sand(), glm::vec3(0.0f), "Seabed Terrain");
    object_->material.receivesCaustics = true;
}

float Terrain::TrenchMask(float x, float z) const
{
    // Long winding abyss on the eastern edge.
    const float trenchCenter = 88.0f + 13.0f * std::sin(z * 0.035f);
    const float eastern = 1.0f - math::SmoothStep(7.0f, 19.0f, std::abs(x - trenchCenter));

    // Bowl-shaped deep trench in the south-west reef edge.
    const float d = std::hypot((x + 98.0f) * 0.75f, (z - 88.0f));
    const float western = 1.0f - math::SmoothStep(9.0f, 23.0f, d);
    return std::max(eastern, western);
}

float Terrain::HeightAt(float x, float z) const
{
    const float nx = x / (2.0f * kWorldHalfSize) + 0.5f;
    const float nz = z / (2.0f * kWorldHalfSize) + 0.5f;

    float height = (math::Fbm(nx, nz, 5, 4, 7) - 0.5f) * 7.0f;
    height += (math::Fbm(nx, nz, 9, 3, 41) - 0.5f) * 2.4f;

    const float trench = TrenchMask(x, z);
    const float trenchFloor = kAbyssY + 2.6f * math::Fbm(nx, nz, 12, 3, 99);
    height = math::Lerp(height, trenchFloor, trench);

    // Level building pads for the five manually modelled zones and central plaza.
    for (const ZoneInfo& zone : Zones())
    {
        const float dist = glm::length(glm::vec2(x, z) - zone.center);
        const float flat = 1.0f - math::SmoothStep(zone.radius * 0.62f, zone.radius * 1.25f, dist);
        height = math::Lerp(height, 0.0f, flat);
    }
    const float central = glm::length(glm::vec2(x, z));
    height = math::Lerp(height, 0.0f, 1.0f - math::SmoothStep(12.0f, 24.0f, central));
    return height;
}

glm::vec3 Terrain::NormalAt(float x, float z) const
{
    constexpr float eps = 0.6f;
    const float hL = HeightAt(x - eps, z);
    const float hR = HeightAt(x + eps, z);
    const float hD = HeightAt(x, z - eps);
    const float hU = HeightAt(x, z + eps);
    return glm::normalize(glm::vec3(hL - hR, 2.0f * eps, hD - hU));
}

bool Terrain::InsideBounds(float x, float z) const
{
    return std::abs(x) <= kWorldHalfSize && std::abs(z) <= kWorldHalfSize;
}

geometry::MeshData Terrain::BuildMesh() const
{
    geometry::MeshData mesh;
    const float step = (2.0f * kWorldHalfSize) / static_cast<float>(kGridDivisions);
    const float invTile = 1.0f / kUvTileSize;
    mesh.vertices.reserve(static_cast<std::size_t>((kGridDivisions + 1) * (kGridDivisions + 1)));
    mesh.indices.reserve(static_cast<std::size_t>(kGridDivisions * kGridDivisions * 6));

    for (int iz = 0; iz <= kGridDivisions; ++iz)
    {
        for (int ix = 0; ix <= kGridDivisions; ++ix)
        {
            const float x = -kWorldHalfSize + step * static_cast<float>(ix);
            const float z = -kWorldHalfSize + step * static_cast<float>(iz);
            const float y = HeightAt(x, z);
            const glm::vec3 normal = NormalAt(x, z);
            const float trench = TrenchMask(x, z);
            const float rocky = math::SmoothStep(0.80f, 0.62f, normal.y);

            const glm::vec3 sand{ 1.00f, 0.94f, 0.76f };
            const glm::vec3 rock{ 0.66f, 0.72f, 0.78f };
            const glm::vec3 deep{ 0.34f, 0.34f, 0.56f };
            const glm::vec3 color = math::Lerp(math::Lerp(sand, rock, rocky), deep, trench);

            mesh.vertices.push_back(oph::Vertex{
                { x, y, z }, normal, { x * invTile, z * invTile }, color
            });
        }
    }

    const int stride = kGridDivisions + 1;
    for (int iz = 0; iz < kGridDivisions; ++iz)
    {
        for (int ix = 0; ix < kGridDivisions; ++ix)
        {
            const auto a = static_cast<GLuint>(iz * stride + ix);
            const auto b = static_cast<GLuint>(iz * stride + ix + 1);
            const auto c = static_cast<GLuint>((iz + 1) * stride + ix);
            const auto d = static_cast<GLuint>((iz + 1) * stride + ix + 1);
            mesh.indices.insert(mesh.indices.end(), { a, c, b, b, c, d });
        }
    }
    return mesh;
}
} // namespace bb
