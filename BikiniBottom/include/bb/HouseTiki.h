#pragma once

#include <bb/HouseBuilders.h>

namespace bb
{
void BuildSquidwardHouse(const HouseBasis& basis,
                         HouseBuckets& buckets,
                         LightSystem& lights,
                         CollisionWorld& collisions);
} // namespace bb