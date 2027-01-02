#pragma once

// PLACEHOLDER — Zone 1: Residential Neighborhood (north side of Main Road).
// Declare the Zone1Residential class here (matching Zone2KrustyKrab.h) with an
// Objects() accessor for its SceneObjects, plus optional Update/Light hooks.
//
// Requirements: five themed houses (rock, pineapple, tiki, conch shell,
// teapot) on the north side of Main Road, at the ends of the five north-side
// turnoffs ordered west -> east at s = -85, -60, -35, -10, +15.
// Keep every house grounded at y = 0 and clear of the 5-unit turnoffs,
// 2.5-radius aprons, curbs and sand drifts.


#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;

class Zone1Residential
{
public:
    Zone1Residential(LightSystem& lights, CollisionWorld& collisions);

    const std::vector<std::unique_ptr<SceneObject>>& Objects() const { return objects_; }
    void Update(float dt);

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
    SceneObject* pineappleDoor_ = nullptr;
    float animTime_ = 0.0f;
};
} // namespace bb