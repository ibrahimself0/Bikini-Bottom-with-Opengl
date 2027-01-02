#include <bb/HouseTiki.h>

#include <bb/LightSystem.h>

namespace bb
{
void BuildSquidwardHouse(const HouseBasis& b,
                         HouseBuckets& buckets,
                         LightSystem& lights,
                         CollisionWorld& collisions)
{
    const float s = b.scale;
    const glm::vec3 moaiBlue{ 0.36f, 0.56f, 0.78f };
    const glm::vec3 trimSlate{ 0.25f, 0.36f, 0.48f };

    geometry::AppendCylinder(buckets.rock, b.anchor + glm::vec3(0.0f, 11.5f * s, 0.0f),
                             7.2f * s, 6.4f * s, 23.0f * s, 16, moaiBlue, true, true);
    geometry::AppendCylinder(buckets.metal, b.anchor + glm::vec3(0.0f, 23.4f * s, 0.0f),
                             7.8f * s, 7.6f * s, 1.5f * s, 16, trimSlate, true, true);

    house_detail::AppendBasisBox(buckets.rock, b.anchor + b.front * (6.4f * s) + glm::vec3(0.0f, 16.5f * s, 0.0f),
                                 b.right, b.up, b.front, { 5.6f * s, 1.5f * s, 1.6f * s }, trimSlate, 1.0f);
    house_detail::AppendBasisBox(buckets.rock, b.anchor + b.front * (7.6f * s) + glm::vec3(0.0f, 12.2f * s, 0.0f),
                                 b.right, b.up, b.front, { 1.8f * s, 4.6f * s, 2.2f * s }, moaiBlue, 1.0f);

    for (int side = -1; side <= 1; side += 2)
    {
        const glm::vec3 eyePos = b.anchor + b.front * (6.8f * s) + b.right * (side * 2.9f * s)
                               + glm::vec3(0.0f, 14.6f * s, 0.0f);
        house_detail::AppendBasisBox(buckets.glass, eyePos, b.right, b.up, b.front,
                                     { 1.35f * s, 0.85f * s, 0.4f * s }, { 0.72f, 0.90f, 0.98f }, 1.0f);
    }

    house_detail::AppendBasisBox(buckets.metal, b.anchor + b.front * (6.9f * s) + glm::vec3(0.0f, 3.0f * s, 0.0f),
                                 b.right, b.up, b.front, { 2.0f * s, 3.0f * s, 0.6f * s },
                                 { 0.34f, 0.28f, 0.22f }, 1.0f);
    geometry::AppendSphere(buckets.glow, b.anchor + b.front * (7.8f * s) + glm::vec3(0.0f, 6.6f * s, 0.0f),
                           0.75f * s, 8, 10, { 1.0f, 0.84f, 0.50f });
    lights.AddPointLight({ b.anchor + b.front * (9.5f * s) + glm::vec3(0.0f, 5.5f * s, 0.0f),
                           { 0.95f, 0.85f, 0.65f }, 28.0f, 1.0f, true });
    house_detail::AddHouseCollider(collisions, b.anchor + glm::vec3(0.0f, 12.0f * s, 0.0f),
                                   { 7.6f * s, 12.0f * s, 7.8f * s }, "Zone1_Squidward_Tiki");
}
} // namespace bb