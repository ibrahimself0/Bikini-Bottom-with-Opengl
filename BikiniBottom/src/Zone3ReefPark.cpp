// PLACEHOLDER — Zone 3: Reef Park (implementation).
// Intentionally empty until this zone is generated.
//
// What must go inside this file:
//   * A themed park entrance sign near the park path mouth at (72, -52).
//   * Coral arches over the curved park path from (72, -52) to (130, -62),
//     with legs planted clear of the 5.5-unit road and its borders.
//   * A Ferris wheel, carousel and slides on the east side around the
//     (130, -62) turnaround apron, all grounded at y = 0.
//   * Geometry grouped by material into SceneObjects, colorful park lights and
//     colliders registered with World, plus any ride animation in Update().


#include <bb/Zone3ReefPark.h>

#include <bb/CollisionWorld.h>
#include <bb/LightSystem.h>
#include <bb/Material.h>
#include <bb/ParkBuilders.h>

namespace bb
{
Zone3ReefPark::Zone3ReefPark(LightSystem& lights, CollisionWorld& collisions)
{
    ParkBuckets park;

    // Centered on the eastern park apron near (130, -62), kept clear of the
    // 5.5-unit curved path coming in from (72, -52).
    const ParkBasis root{ { 0.0f, 0.0f, 70.0f}, 34.0f - 90.0f, 1.25f };

    BuildParkPad(root, park);
    BuildFerrisWheel({ root.anchor + glm::vec3(2.0f, 0.0f, -8.0f), 15.0f, 0.95f }, park, 0.0f);
    BuildDropTower({ root.anchor + glm::vec3(15.5f, 0.0f, -6.0f), -20.0f, 0.95f }, park);
    BuildCarousel({ root.anchor + glm::vec3(6.5f, 0.0f, 5.5f), 0.0f, 0.90f }, park);
    BuildSwanSpinner({ root.anchor + glm::vec3(16.0f, 0.0f, 11.0f), 0.0f, 0.85f }, park);
    BuildBumperArena({ root.anchor + glm::vec3(-10.5f, 0.0f, 4.0f), 0.0f, 0.92f }, park);
    BuildCircusTent({ root.anchor + glm::vec3(-1.5f, 0.0f, 15.5f), 0.0f, 0.90f }, park);
    BuildStallRow({ root.anchor + glm::vec3(-10.5f, 0.0f, -11.0f), 25.0f, 0.90f }, park);
    BuildParkProps(root, park);

    // Move buckets into SceneObjects after all park geometry is built.
    Material groundMat = materials::Flat({ 1.0f, 1.0f, 1.0f }, 12.0f, 0.04f);
    groundMat.texture.clear();

    Material structMat = materials::Flat({ 1.0f, 1.0f, 1.0f }, 20.0f, 0.06f);
    structMat.texture.clear();

    Material accentMat = materials::Flat({ 1.0f, 1.0f, 1.0f }, 28.0f, 0.08f);
    accentMat.texture.clear();

    Material spongeBobMat = materials::Flat({ 1.0f, 1.0f, 1.0f }, 16.0f, 0.02f);
    spongeBobMat.texture = "spongbob";
    spongeBobMat.emissive = glm::vec3(0.28f, 0.29f, 0.30f); // neutral-ish lift; tune in shader
    spongeBobMat.twoSided = true;
    spongeBobMat.receivesCaustics = false;

    if (!park.ground.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.ground), groundMat, glm::vec3(0.0f), "Zone3_Ground"));
    if (!park.structure.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.structure), structMat, glm::vec3(0.0f), "Zone3_Structure"));
    if (!park.accent.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.accent), accentMat, glm::vec3(0.0f), "Zone3_Accent"));
    if (!park.wood.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.wood), materials::Wood(), glm::vec3(0.0f), "Zone3_Wood"));
    if (!park.metal.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.metal), materials::Metal(), glm::vec3(0.0f), "Zone3_Metal"));
    if (!park.spongebob.Empty())
        objects_.push_back(std::make_unique<SceneObject>(std::move(park.spongebob), spongeBobMat, glm::vec3(0.0f), "Zone3_SpongeBobStatues"));
    if (!park.glow.Empty())
        objects_.push_back(std::make_unique<SceneObject>(
            std::move(park.glow), materials::Glow({ 1.0f, 0.86f, 0.52f }, 1.15f), glm::vec3(0.0f), "Zone3_Glow"));

    (void)lights;
    (void)collisions;
}

void Zone3ReefPark::Update(float dt)
{
    animTime_ += dt;
}
} // namespace bb