#include <bb/HouseStone.h>

#include <bb/CollisionWorld.h>

#include <cmath>
#include <cstdio>

namespace bb
{
namespace
{
glm::vec3 ToWorld(const HouseBasis& b, const glm::vec3& local)
{
    return b.anchor
           + b.right * local.x
           + b.up * local.y
           + b.front * local.z;
}

void AppendLocalBox(geometry::MeshData& mesh,
                    const HouseBasis& b,
                    const glm::vec3& localCenter,
                    const glm::vec3& localHalf,
                    const glm::vec3& color,
                    float uvTile = 2.0f)
{
    house_detail::AppendBasisBox(mesh, ToWorld(b, localCenter),
                                 b.right, b.up, b.front,
                                 localHalf, color, uvTile);
}

void AppendStoneCourse(geometry::MeshData& mesh,
                       const HouseBasis& b,
                       const glm::vec3& wallCenter,
                       const glm::vec3& wallTangent,
                       const glm::vec3& wallOutNormal,
                       float wallWidth,
                       float y,
                       float stoneHeight,
                       int count,
                       int seedOffset)
{
    const float gap = 0.14f;
    const float cellW = wallWidth / static_cast<float>(count);
    const float halfW = std::max(0.18f, cellW * 0.5f - gap);
    const float halfH = stoneHeight * 0.5f;
    const float halfD = 0.16f;

    glm::vec3 tangent = glm::normalize(wallTangent);
    glm::vec3 outN = glm::normalize(wallOutNormal);
    glm::vec3 up = glm::normalize(glm::cross(outN, tangent));
    if (up.y < 0.0f)
    {
        up = -up;
    }
    tangent = glm::normalize(glm::cross(up, outN));

    for (int i = 0; i < count; ++i)
    {
        const float t = -wallWidth * 0.5f + (static_cast<float>(i) + 0.5f) * cellW;
        const int h = (i * 73 + seedOffset * 19) & 0xFF;
        const float shade = 0.84f + (static_cast<float>(h) / 255.0f) * 0.24f;
        const glm::vec3 stoneColor = glm::vec3(0.56f, 0.58f, 0.62f) * shade;

        const glm::vec3 center = glm::vec3(wallCenter.x, y, wallCenter.z)
                               + tangent * t
                               + outN * (halfD * 0.65f);
        house_detail::AppendBasisBox(mesh, center, tangent, up, outN,
                                     { halfW, halfH, halfD }, stoneColor, 1.0f);
    }
}
} // namespace

void BuildStoneHouse(const HouseBasis& b,
                     HouseBuckets& buckets,
                     CollisionWorld& collisions,
                     int instanceIndex)
{
   // const float s = (b.scale > 0.0f) ? b.scale : 0.62f;
    const float s = 1.2;
    const float halfW = 3.6f * s;
    const float halfD = 3.2f * s;
    const float wallH = 4.4f * s;

    const glm::vec3 baseGray{ 0.48f, 0.50f, 0.54f };
    const glm::vec3 trimGray{ 0.34f, 0.36f, 0.40f };
    const glm::vec3 roofColor{ 0.38f, 0.40f, 0.45f };
    const glm::vec3 doorColor{ 0.36f, 0.24f, 0.16f };
    const glm::vec3 frameColor{ 0.78f, 0.76f, 0.72f };
    const glm::vec3 glassColor{ 0.66f, 0.88f, 0.98f };

    // Foundation slab
    AppendLocalBox(buckets.rock, b, { 0.0f, 0.25f * s, 0.0f },
                   { halfW + 0.45f * s, 0.25f * s, halfD + 0.45f * s },
                   trimGray, 2.0f);

    // Main gray house body
    AppendLocalBox(buckets.rock, b, { 0.0f, 0.5f * s + wallH * 0.5f, 0.0f },
                   { halfW, wallH * 0.5f, halfD }, baseGray, 2.0f);

    // Sloped / tiered roof cap
    AppendLocalBox(buckets.rock, b, { 0.0f, 0.5f * s + wallH + 0.55f * s, 0.0f },
                   { halfW + 0.55f * s, 0.55f * s, halfD + 0.55f * s },
                   roofColor, 2.0f);
    AppendLocalBox(buckets.rock, b, { 0.0f, 0.5f * s + wallH + 1.25f * s, 0.0f },
                   { halfW * 0.65f, 0.45f * s, halfD * 0.65f },
                   roofColor * 1.08f, 1.5f);

    // External "stone drawings" (raised masonry courses on all 4 outside walls)
    const int rows = 3;
    const float courseH = (wallH / static_cast<float>(rows)) * 0.72f;
    for (int r = 0; r < rows; ++r)
    {
        const float y = b.anchor.y + (0.5f * s) + ((static_cast<float>(r) + 0.5f) * (wallH / rows));
        const int stagger = (r % 2 == 0) ? 3 : 11;

        // Front wall (facing spur)
        const glm::vec3 frontWall = ToWorld(b, { 0.0f, 0.0f, halfD });
        AppendStoneCourse(buckets.rock, b, frontWall, b.right, b.front,
                          halfW * 1.85f, y, courseH, 5, instanceIndex * 31 + stagger);

        // Back wall
        const glm::vec3 backWall = ToWorld(b, { 0.0f, 0.0f, -halfD });
        AppendStoneCourse(buckets.rock, b, backWall, -b.right, -b.front,
                          halfW * 1.85f, y, courseH, 5, instanceIndex * 31 + stagger + 5);

        // Right wall
        const glm::vec3 rightWall = ToWorld(b, { halfW, 0.0f, 0.0f });
        AppendStoneCourse(buckets.rock, b, rightWall, -b.front, b.right,
                          halfD * 1.85f, y, courseH, 4, instanceIndex * 31 + stagger + 11);

        // Left wall
        const glm::vec3 leftWall = ToWorld(b, { -halfW, 0.0f, 0.0f });
        AppendStoneCourse(buckets.rock, b, leftWall, b.front, -b.right,
                          halfD * 1.85f, y, courseH, 4, instanceIndex * 31 + stagger + 17);
    }

    // Door on the front wall (offset slightly right of center)
    const float doorH = 2.1f * s;
    AppendLocalBox(buckets.wood, b, { -1.15f * s, 0.5f * s + doorH * 0.5f, halfD + 0.16f * s },
                   { 0.72f * s, doorH * 0.5f, 0.18f * s }, doorColor, 1.0f);

    // Framed window on the front wall (offset to the other side)
    const float winY = 0.5f * s + 2.35f * s;
    const float winX = 1.45f * s;
    AppendLocalBox(buckets.wood, b, { winX, winY, halfD + 0.18f * s },
                   { 0.92f * s, 0.82f * s, 0.16f * s }, frameColor, 1.0f);
    AppendLocalBox(buckets.glass, b, { winX, winY, halfD + 0.28f * s },
                   { 0.72f * s, 0.62f * s, 0.08f * s }, glassColor, 1.0f);

    // Warm window/porch glow
    geometry::AppendSphere(buckets.glow,
                           ToWorld(b, { winX, winY, halfD + 0.45f * s }),
                           0.28f * s, 8, 8, { 1.0f, 0.86f, 0.55f });

    char tag[64];
    std::snprintf(tag, sizeof(tag), "Zone1_StoneHouse_%d", instanceIndex);
    house_detail::AddHouseCollider(
        collisions,
        ToWorld(b, { 0.0f, 0.5f * s + (wallH + 1.0f * s) * 0.5f, 0.0f }),
        { halfW + 0.5f * s, (wallH + 1.2f * s) * 0.5f, halfD + 0.5f * s },
        tag);
}
} // namespace bb