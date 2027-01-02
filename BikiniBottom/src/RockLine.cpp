#include <bb/RockLine.h>

#include <algorithm>
#include <cmath>

namespace bb
{
namespace
{
float Hash01(int n)
{
    unsigned int x = static_cast<unsigned int>(n) * 747796405u + 2891336453u;
    x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
    x = (x >> 22u) ^ x;
    return static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}
} // namespace

void AppendRockLine(geometry::MeshData& mesh, const RockLineSpec& spec)
{
    const glm::vec2 delta = spec.endXZ - spec.startXZ;
    const float length = glm::length(delta);
    if (length < 1e-4f)
    {
        return;
    }

    const glm::vec2 tangent = delta / length;
    const glm::vec2 side{ -tangent.y, tangent.x };
    const float step = std::max(0.6f, spec.spacing);
    const int count = std::max(2, static_cast<int>(std::floor(length / step)) + 1);

    for (int i = 0; i < count; ++i)
    {
        const float t = (count > 1) ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.5f;
        const int baseSeed = spec.seed * 1009 + i * 97;

        const float jitter = (Hash01(baseSeed + 1) * 2.0f - 1.0f) * spec.lateralJitter;
        const glm::vec2 posXZ = spec.startXZ + delta * t + side * jitter;

        const float scaleVar = 0.65f + Hash01(baseSeed + 2) * 0.45f;
        const float aspectX = 0.85f + Hash01(baseSeed + 3) * 0.30f;
        const float aspectY = 0.75f + Hash01(baseSeed + 4) * 0.35f;
        const float aspectZ = 0.85f + Hash01(baseSeed + 5) * 0.30f;

        const glm::vec3 radii{
            spec.baseScale.x * scaleVar * aspectX,
            spec.baseScale.y * scaleVar * aspectY,
            spec.baseScale.z * scaleVar * aspectZ
        };

        const float shade = 0.82f + Hash01(baseSeed + 6) * 0.24f;
        const glm::vec3 color = glm::vec3(0.54f, 0.55f, 0.57f) * shade;
        const int rockSeed = 100 + ((baseSeed + 7) & 0x7FFF);

        // Embed slightly into the seabed so rocks never float on uneven terrain.
        const glm::vec3 center{ posXZ.x, radii.y * 0.55f, posXZ.y };
        geometry::AppendRock(mesh, center, radii, rockSeed, color);
    }
}
} // namespace bb