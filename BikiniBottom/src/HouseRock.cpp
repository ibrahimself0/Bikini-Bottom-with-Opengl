#include <bb/HouseRock.h>

#include <bb/LightSystem.h>

namespace bb
{
void BuildPatrickHouse(const HouseBasis& b,
                       HouseBuckets& buckets,
                       LightSystem& lights,
                       CollisionWorld& collisions)
{
    const float s = b.scale;

    geometry::AppendEllipsoid(buckets.rock, b.anchor + glm::vec3(0.0f, 4.6f * s, 0.0f),
                              { 10.5f * s, 6.2f * s, 9.6f * s }, 18, 22, { 0.62f, 0.32f, 0.30f });
    geometry::AppendRock(buckets.rock,
                         b.anchor + b.right * (7.5f * s) + b.front * (4.5f * s) + glm::vec3(0.0f, 2.0f * s, 0.0f),
                         { 3.4f * s, 2.2f * s, 3.0f * s }, 19, { 0.52f, 0.28f, 0.26f });
    geometry::AppendRock(buckets.coral,
                         b.anchor - b.right * (7.0f * s) + b.front * (5.0f * s) + glm::vec3(0.0f, 1.8f * s, 0.0f),
                         { 2.6f * s, 1.8f * s, 2.4f * s }, 27, { 0.86f, 0.48f, 0.50f });

    house_detail::AppendBasisBox(buckets.rock, b.anchor + b.front * (9.0f * s) + glm::vec3(0.0f, 1.2f * s, 0.0f),
                                 b.right, b.up, b.front, { 3.2f * s, 1.2f * s, 1.4f * s },
                                 { 0.45f, 0.26f, 0.24f }, 1.0f);
    geometry::AppendSphere(buckets.glow, b.anchor + b.front * (9.8f * s) + glm::vec3(0.0f, 2.8f * s, 0.0f),
                           0.7f * s, 8, 10, { 1.0f, 0.78f, 0.44f });
    lights.AddPointLight({ b.anchor + b.front * (11.0f * s) + glm::vec3(0.0f, 4.5f * s, 0.0f),
                           { 1.0f, 0.76f, 0.42f }, 28.0f, 1.0f, true });
    house_detail::AddHouseCollider(collisions, b.anchor + glm::vec3(0.0f, 5.5f * s, 0.0f),
                                   { 10.6f * s, 5.5f * s, 9.8f * s }, "Zone1_Patrick_Rock");
}
} // namespace bb