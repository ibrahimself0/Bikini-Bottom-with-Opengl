#include <bb/HousePineapple.h>

#include <bb/LightSystem.h>
#include <bb/Material.h>

#include <cmath>

namespace bb
{
namespace
{
constexpr float kPi = 3.14159265359f;
} // namespace

SceneObject* BuildPineappleHouse(const HouseBasis& b,
                                 HouseBuckets& buckets,
                                 std::vector<std::unique_ptr<SceneObject>>& objects,
                                 LightSystem& lights,
                                 CollisionWorld& collisions)
{
    const float s = b.scale;

    geometry::AppendCylinder(buckets.wood, b.anchor + glm::vec3(0.0f, 0.8f * s, 0.0f),
                             8.8f * s, 8.5f * s, 1.6f * s, 20, { 0.62f, 0.44f, 0.26f }, true, true);
    geometry::AppendEllipsoid(buckets.pineappleBody, b.anchor + glm::vec3(0.0f, 10.6f * s, 0.0f),
                              { 8.0f * s, 10.2f * s, 8.0f * s }, 20, 24, { 1.0f, 0.56f, 0.14f });

    for (int i = 0; i < 8; ++i)
    {
        const float a = (2.0f * kPi * static_cast<float>(i)) / 8.0f;
        const glm::vec3 tipOffset = b.right * (std::cos(a) * 3.6f * s) + b.front * (std::sin(a) * 3.6f * s);
        house_detail::AppendBeam(buckets.coral,
                                 b.anchor + glm::vec3(0.0f, 19.8f * s, 0.0f) + tipOffset * 0.35f,
                                 b.anchor + glm::vec3(0.0f, 26.5f * s, 0.0f) + tipOffset,
                                 1.45f * s, { 0.20f, 0.84f, 0.32f });
    }

    for (int side = -1; side <= 1; side += 2)
    {
        const glm::vec3 winPos = b.anchor + b.front * (7.6f * s) + b.right * (side * 3.4f * s)
                               + glm::vec3(0.0f, 10.2f * s, 0.0f);
        geometry::AppendCylinder(buckets.wood, winPos, 1.9f * s, 1.9f * s, 0.9f * s, 14,
                                 { 0.45f, 0.30f, 0.18f }, true, true);
        geometry::AppendCylinder(buckets.glass, winPos + b.front * (0.35f * s), 1.45f * s, 1.45f * s, 0.4f * s, 14,
                                 { 0.72f, 0.92f, 1.0f }, true, true);
    }

    house_detail::AppendBeam(buckets.coral,
                             b.anchor - b.right * (7.6f * s) + glm::vec3(0.0f, 11.5f * s, 0.0f),
                             b.anchor - b.right * (11.5f * s) + glm::vec3(0.0f, 14.5f * s, 0.0f),
                             1.25f * s, { 0.22f, 0.82f, 0.34f });

    geometry::MeshData doorMesh;
    house_detail::AppendBasisBox(doorMesh, { 0.0f, 2.8f * s, 0.0f },
                                 { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f },
                                 { 1.85f * s, 2.8f * s, 0.45f * s }, { 0.44f, 0.58f, 0.84f }, 1.0f);
    auto doorObj = std::make_unique<SceneObject>(
        std::move(doorMesh), materials::Wood(), b.anchor + b.front * (7.8f * s), "Zone1_SpongeBobDoor");
    doorObj->rotation.y = b.yawDeg;
    SceneObject* doorPtr = doorObj.get();
    objects.push_back(std::move(doorObj));

    geometry::AppendCylinder(buckets.glow, b.anchor + glm::vec3(0.0f, 3.2f * s, 0.0f),
                             2.2f * s, 2.2f * s, 4.0f * s, 12, { 1.0f, 0.86f, 0.52f }, true, true);
    lights.AddPointLight({ b.anchor + b.front * (9.5f * s) + glm::vec3(0.0f, 5.5f * s, 0.0f),
                           { 1.0f, 0.82f, 0.46f }, 32.0f, 1.2f, true });
    house_detail::AddHouseCollider(collisions, b.anchor + glm::vec3(0.0f, 10.0f * s, 0.0f),
                                   { 8.6f * s, 10.0f * s, 8.6f * s }, "Zone1_SpongeBob_Pineapple");
    return doorPtr;
}
} // namespace bb
