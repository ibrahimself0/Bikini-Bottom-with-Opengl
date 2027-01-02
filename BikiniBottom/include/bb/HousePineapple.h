#pragma once

#include <bb/HouseBuilders.h>

namespace bb
{
SceneObject* BuildPineappleHouse(const HouseBasis& basis,
                                 HouseBuckets& buckets,
                                 std::vector<std::unique_ptr<SceneObject>>& objects,
                                 LightSystem& lights,
                                 CollisionWorld& collisions);
} // namespace bb