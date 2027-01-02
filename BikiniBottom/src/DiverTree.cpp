#include <bb/DiverTree.h>

#include <algorithm>
#include <cmath>

namespace bb
{
namespace
{
constexpr float kPi = 3.14159265359f;

glm::vec3 ToWorld(const glm::vec3& anchor,
                  const glm::vec3& right,
                  const glm::vec3& up,
                  const glm::vec3& front,
                  const glm::vec3& local)
{
    return anchor + right * local.x + up * local.y + front * local.z;
}

void AppendLocalBox(geometry::MeshData& mesh,
                    const glm::vec3& anchor,
                    const glm::vec3& right,
                    const glm::vec3& up,
                    const glm::vec3& front,
                    const glm::vec3& localCenter,
                    const glm::vec3& localHalf,
                    const glm::vec3& color)
{
    house_detail::AppendBasisBox(mesh,
                                 ToWorld(anchor, right, up, front, localCenter),
                                 right, up, front,
                                 localHalf, color, 1.0f);
}
} // namespace

void BuildDiverTree(const DiverTreeSpec& spec, HouseBuckets& buckets)
{
    const float s = (spec.scale > 0.0f) ? spec.scale : 1.0f;

    glm::vec3 front = spec.front;
    front.y = 0.0f;
    if (glm::length(front) < 1e-4f)
    {
        front = { 0.0f, 0.0f, 1.0f };
    }
    front = glm::normalize(front);

    const glm::vec3 up{ 0.0f, 1.0f, 0.0f };
    const glm::vec3 right = glm::normalize(glm::cross(up, front));

    // 1. Trunk (embedded slightly so it never floats on seabed slopes)
    geometry::AppendCylinder(buckets.wood,
                             spec.anchor + up * (1.2f * s),
                             0.78f * s, 0.62f * s, 2.8f * s, 10,
                             { 0.40f, 0.25f, 0.14f }, true, true);

    // 2. Tiered pine boughs (4 overlapping cones from wide base to sharp tip)
    struct Tier
    {
        float yBase;
        float height;
        float radius;
        float shade;
    };
    const Tier tiers[4] = {
        { 2.1f, 3.6f, 3.8f, 0.88f },
        { 4.3f, 3.4f, 3.0f, 0.96f },
        { 6.3f, 3.1f, 2.1f, 1.03f },
        { 8.0f, 2.8f, 1.2f, 1.10f },
    };

    for (int t = 0; t < 4; ++t)
    {
        const Tier& tier = tiers[t];
        const glm::vec3 green = glm::vec3(0.11f, 0.44f, 0.16f) * tier.shade;
        const int segs = 14;
        const glm::vec3 basePos = spec.anchor + up * (tier.yBase * s);
        const glm::vec3 tipPos  = basePos + up * (tier.height * s);

        for (int i = 0; i < segs; ++i)
        {
            const float a0 = (2.0f * kPi * static_cast<float>(i)) / segs;
            const float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / segs;
            const float jitter0 = 0.88f + 0.22f * std::sin(static_cast<float>(i * 3 + spec.seed * 7 + t));
            const float jitter1 = 0.88f + 0.22f * std::sin(static_cast<float>((i + 1) * 3 + spec.seed * 7 + t));

            const glm::vec3 p0 = basePos + (right * std::cos(a0) + front * std::sin(a0)) * (tier.radius * jitter0 * s);
            const glm::vec3 p1 = basePos + (right * std::cos(a1) + front * std::sin(a1)) * (tier.radius * jitter1 * s);
            const glm::vec3 nrm = glm::normalize(glm::cross(p1 - p0, tipPos - p0));

            geometry::AppendFace(buckets.coral, p0, p1, tipPos, tipPos, nrm, green, { 0.5f, 1.0f });
        }
    }

    // 3. Orange diving mask + glass lens on the front
    const glm::vec3 maskOrange{ 0.96f, 0.46f, 0.08f };
    const glm::vec3 lensBlue{ 0.36f, 0.78f, 0.96f };

    AppendLocalBox(buckets.coral, spec.anchor, right, up, front,
                   { 0.0f, 6.2f * s, 1.85f * s },
                   { 1.35f * s, 0.72f * s, 0.42f * s }, maskOrange);
    AppendLocalBox(buckets.glass, spec.anchor, right, up, front,
                   { 0.0f, 6.2f * s, 2.24f * s },
                   { 1.02f * s, 0.48f * s, 0.12f * s }, lensBlue);

    // 4. Regulator medallion + hose loop around the lower front/sides
    const glm::vec3 hoseDark{ 0.12f, 0.14f, 0.18f };
    geometry::AppendCylinder(buckets.metal,
                             ToWorld(spec.anchor, right, up, front, { 0.0f, 4.75f * s, 2.35f * s }),
                             0.55f * s, 0.55f * s, 0.35f * s, 12,
                             { 0.48f, 0.52f, 0.86f }, true, true);

    const int hoseSegs = 12;
    for (int i = 0; i < hoseSegs; ++i)
    {
        const float u0 = -0.55f * kPi + kPi * (static_cast<float>(i) / hoseSegs);
        const float u1 = -0.55f * kPi + kPi * (static_cast<float>(i + 1) / hoseSegs);

        const glm::vec3 p0 = ToWorld(spec.anchor, right, up, front,
                                     { std::sin(u0) * 2.55f * s, 4.85f * s, std::cos(u0) * 2.35f * s });
        const glm::vec3 p1 = ToWorld(spec.anchor, right, up, front,
                                     { std::sin(u1) * 2.55f * s, 4.85f * s, std::cos(u1) * 2.35f * s });
        house_detail::AppendBeam(buckets.metal, p0, p1, 0.24f * s, hoseDark);
    }

    // 5. Twin yellow scuba tanks on the back
    const glm::vec3 tankYellow{ 0.98f, 0.82f, 0.10f };
    for (int side = -1; side <= 1; side += 2)
    {
        const glm::vec3 tankPos = ToWorld(spec.anchor, right, up, front,
                                          { side * 0.78f * s, 5.1f * s, -2.05f * s });
        geometry::AppendCylinder(buckets.metal, tankPos,
                                 0.62f * s, 0.62f * s, 3.6f * s, 12,
                                 tankYellow, true, true);
        geometry::AppendSphere(buckets.metal, tankPos + up * (1.8f * s),
                               0.62f * s, 8, 10, tankYellow);
    }
}
} // namespace bb