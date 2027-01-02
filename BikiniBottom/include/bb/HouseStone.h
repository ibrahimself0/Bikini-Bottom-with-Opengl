#pragma once

#include <bb/HouseBuilders.h>

namespace bb
{
void BuildStoneHouse(const HouseBasis& basis,
                     HouseBuckets& buckets,
                     CollisionWorld& collisions,
                     int instanceIndex);
} // namespace bb