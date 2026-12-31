#include <bb/Terrain.h>
#include <bb/MathUtils.h>

#include <algorithm>
#include <cmath>

namespace bb
{
namespace
{
constexpr int kGridDivisions = 160;
constexpr float kUvTileSize = 8.0f;
} // namespace

Terrain::Terrain()
{
    object_ = std::make_unique<SceneObject>(BuildMesh(), materials::Sand(), glm::vec3(0.0f), "Seabed Terrain");
    object_->material.receivesCaustics = true;
}

float Terrain::TrenchMask(float /*x*/, float /*z*/) const
{
    // Level seabed layout: no trenches.
    return 0.0f;
}

float Terrain::HeightAt(float /*x*/, float /*z*/) const
{
    // Completely flat ground so the layout reads like a clean map.
    return 0.0f;
}

glm::vec3 Terrain::NormalAt(float /*x*/, float /*z*/) const
{
    return { 0.0f, 1.0f, 0.0f };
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

    const glm::vec3 sand{ 1.00f, 0.94f, 0.76f };
    for (int iz = 0; iz <= kGridDivisions; ++iz)
    {
        for (int ix = 0; ix <= kGridDivisions; ++ix)
        {
            const float x = -kWorldHalfSize + step * static_cast<float>(ix);
            const float z = -kWorldHalfSize + step * static_cast<float>(iz);
            mesh.vertices.push_back(oph::Vertex{
                { x, 0.0f, z }, { 0.0f, 1.0f, 0.0f }, { x * invTile, z * invTile }, sand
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
