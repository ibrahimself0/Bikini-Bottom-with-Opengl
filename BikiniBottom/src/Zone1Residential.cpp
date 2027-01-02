// PLACEHOLDER — Zone 1: Residential Neighborhood (implementation).
// Intentionally empty until this zone is generated.
//
// What must go inside this file:
//   * The five north-side themed houses, west -> east:
//       ROCK, PINEAPPLE, TIKI, CONCH SHELL, TEAPOT.
//   * Each house placed at the end of its turnoff off the Main Road
//     (s = -85, -60, -35, -10, +15, 26 units along the north normal),
//     grounded at y = 0, with doors facing the turnoff and no road overlap.
//   * Group geometry by material into geometry::MeshData / SceneObject pairs,
//     add warm residential point lights and AABB colliders via World's
//     LightSystem / CollisionWorld, and expose the objects to World::Render.

#include <bb/Zone1Residential.h>
#include <bb/DiverTree.h>
#include <bb/CollisionWorld.h>
#include <bb/HouseBuilders.h>
#include <bb/HousePineapple.h>
#include <bb/HouseRock.h>
#include <bb/HouseTiki.h>
#include <bb/LightSystem.h>
#include <bb/Material.h>
#include <bb/MathUtils.h>
#include <bb/HouseStone.h>
#include <bb/RockLine.h>

#include <cmath>

namespace bb
{

    

Zone1Residential::Zone1Residential(LightSystem& lights, CollisionWorld& collisions)
{
    HouseBuckets buckets;

    const glm::vec2 north = house_detail::NorthNormal();
    const glm::vec2 leftMouth = house_detail::PointOnMain(-92.0f);
    const glm::vec2 rightMouth = house_detail::PointOnMain(-12.0f);

    // Ordered west -> east along the courtyard facing Main Road:
    //   1. SpongeBob (Pineapple)
    //   2. Squidward (Tiki)
    //   3. Patrick (Rock)
    const glm::vec2 spongeBobXZ = math::Lerp(leftMouth, rightMouth, 0.21f) + north * 17.5f;
    const glm::vec2 squidwardXZ  = math::Lerp(leftMouth, rightMouth, 0.50f) + north * 18.0f;
    const glm::vec2 patrickXZ    = math::Lerp(leftMouth, rightMouth, 0.79f) + north * 17.5f;

    pineappleDoor_ = BuildPineappleHouse(house_detail::MakeHouseBasis(spongeBobXZ),
                                         buckets, objects_, lights, collisions);
    BuildSquidwardHouse(house_detail::MakeHouseBasis(squidwardXZ),
                        buckets, lights, collisions);
    BuildPatrickHouse(house_detail::MakeHouseBasis(patrickXZ),
                      buckets, lights, collisions);

    // Build all 8 spur stone houses BEFORE moving `buckets` into `SceneObject`s.
    struct SpurCircleSpec
    {
        float s;
        float forkDepth;
        float circleRadius;
        float spurLength;
        float angleOffsetRad;
    };

    const SpurCircleSpec circles[2] = {
        { -92.0f, 34.0f,  9.2f, 14.0f, -0.24f },
        { -12.0f, 36.0f, 10.5f, 17.0f,  0.12f },
    };

    const float northYaw = std::atan2(north.y, north.x);
    int stoneIndex = 0;

    for (const SpurCircleSpec& c : circles)
    {
        const glm::vec2 mouth = house_detail::PointOnMain(c.s);
        const glm::vec2 center = mouth + north * c.forkDepth;

        const float spurAngles[4] = {
            northYaw + c.angleOffsetRad - 1.15f,
            northYaw + c.angleOffsetRad - 0.38f,
            northYaw + c.angleOffsetRad + 0.38f,
            northYaw + c.angleOffsetRad + 1.15f,
        };

        for (float ang : spurAngles)
        {
            const glm::vec2 dir{ std::cos(ang), std::sin(ang) };
            const glm::vec2 spurEnd = center + dir * (c.circleRadius + c.spurLength);

            // Face back toward the circle along -dir.
            const glm::vec3 front = glm::normalize(glm::vec3(-dir.x, 0.0f, -dir.y));
            const glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front));
            const float yawDeg = glm::degrees(std::atan2(front.x, front.z));

            HouseBasis spurBasis{
                glm::vec3(spurEnd.x, 0.0f, spurEnd.y),
                front,
                right,
                glm::vec3(0.0f, 1.0f, 0.0f),
                yawDeg,
                1.2f
            };

            BuildStoneHouse(spurBasis, buckets, collisions, stoneIndex++);
        }
    }

    Material glassMaterial{ { 0.62f, 0.88f, 0.98f }, "", 0.45f, 96.0f, 0.55f,
                            { 0.02f, 0.06f, 0.09f }, false, false };
    Material pineappleMat = materials::Flat(glm::vec3(1.0f), 28.0f, 0.05f);
    pineappleMat.color = glm::vec3(0.96f, 0.44f, 0.08f);
    pineappleMat.texture.clear();


    //draw rocks line 
    const glm::vec2 bay01 = math::Lerp(leftMouth, rightMouth, 0.365f);
    const glm::vec2 bay12 = math::Lerp(leftMouth, rightMouth, 0.635f);

    AppendRockLine(buckets.rock, RockLineSpec{
        bay01 + north * 8.5f,
        bay01 + north * 30.0f,
        2.5f,
        0.45f,
        { 1.45f, 1.05f, 1.35f },
        11
    });
    AppendRockLine(buckets.rock, RockLineSpec{
        bay12 + north * 8.5f,
        bay12 + north * 30.0f,
        2.5f,
        0.45f,
        { 1.45f, 1.05f, 1.35f },
        29
    });
    
// draw trees
    const glm::vec2 leftCircleCenter  = leftMouth + north * 34.0f;
    const glm::vec2 rightCircleCenter = rightMouth + north * 36.0f;
    const glm::vec3 mainRoadFront{ -north.x, 0.0f, -north.y }; // face toward the viewer / Main Road
    constexpr float kRoadWidth = 12.0f;

    // 1. Left red mark (3x closer to the left roundabout center)
    const glm::vec3 north4{ north.x, 0.0f, north.y };
    const glm::vec3 right4 = glm::vec3(0.15f, 0.0f, -0.6f);
    const glm::vec3 leftTreeBase{ leftCircleCenter.x + 3.0f * kRoadWidth - 24.0f, 0.0f, leftCircleCenter.y + 2.0f };
    constexpr float kTreeWidth = 7.6f * 1.05f; // ~8.0f units

    BuildDiverTree(DiverTreeSpec{
        leftTreeBase - right4 * (5.0f * kTreeWidth),
        mainRoadFront, 1.05f, 1
    }, buckets);

    // 2. Middle red mark (2x deeper along north)
    BuildDiverTree(DiverTreeSpec{
        glm::vec3(squidwardXZ.x, 0.0f, squidwardXZ.y) + glm::vec3(north.x, 0.0f, north.y) * (16.5f + 4.0f * kRoadWidth),
        mainRoadFront, 1.00f, 2
    }, buckets);

    BuildDiverTree(DiverTreeSpec{
        glm::vec3(squidwardXZ.x, 0.0f, squidwardXZ.y) + glm::vec3(north.x, 0.0f, north.y) * (16.5f + 3.0f * kRoadWidth),
        mainRoadFront, 1.00f, 2
    }, buckets);

    const glm::vec3 north3{ north.x, 0.0f, north.y };
        const glm::vec3 right3 = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), north3));
        const glm::vec3 basePos = glm::vec3(squidwardXZ.x, 0.0f, squidwardXZ.y)
                                + north3 * (16.5f + 3.0f * kRoadWidth);
        constexpr float kSideOffset = 6.0f;

        BuildDiverTree(DiverTreeSpec{
            basePos - right3 * kSideOffset,
            mainRoadFront, 1.00f, 2
        }, buckets);

        BuildDiverTree(DiverTreeSpec{
            basePos + right3 * kSideOffset,
            mainRoadFront, 1.00f, 3
        }, buckets);
    BuildDiverTree(DiverTreeSpec{
        glm::vec3(squidwardXZ.x, 0.0f, squidwardXZ.y) + glm::vec3(north.x, 0.0f, north.y) * (16.5f + 1.7f * kRoadWidth),
        mainRoadFront, 1.00f, 2
    }, buckets);

    // 3. Right red mark (1x to the left)
    BuildDiverTree(DiverTreeSpec{
        glm::vec3(rightCircleCenter.x - kRoadWidth + 30.0f, 0.0f, rightCircleCenter.y + 12.0f),
        mainRoadFront, 1.05f, 3
    }, buckets);

    if (!buckets.rock.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.rock), materials::Rock(), glm::vec3(0.0f), "Zone1_Rock"));
    if (!buckets.wood.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.wood), materials::Wood(), glm::vec3(0.0f), "Zone1_Wood"));
    if (!buckets.coral.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.coral), materials::Coral(), glm::vec3(0.0f), "Zone1_Coral"));
    if (!buckets.metal.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.metal), materials::Metal(), glm::vec3(0.0f), "Zone1_Metal"));
    if (!buckets.pineappleBody.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.pineappleBody), pineappleMat, glm::vec3(0.0f), "Zone1_Pineapple"));
    if (!buckets.glass.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(buckets.glass), glassMaterial, glm::vec3(0.0f), "Zone1_Glass"));
    if (!buckets.glow.Empty())
        objects_.push_back(std::make_unique<SceneObject>(
            std::move(buckets.glow), materials::Glow({ 1.0f, 0.84f, 0.48f }, 1.15f), glm::vec3(0.0f), "Zone1_Glow"));
}
void Zone1Residential::Update(float dt)
{
    animTime_ += dt;
    if (pineappleDoor_ != nullptr)
    {
        pineappleDoor_->rotation.z = std::sin(animTime_ * 1.4f) * 8.0f;
    }
}
} // namespace bb

