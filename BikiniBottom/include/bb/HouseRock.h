#pragma once

#include <bb/HouseBuilders.h>

namespace bb
{
void BuildPatrickHouse(const HouseBasis& basis,
                       HouseBuckets& buckets,
                       LightSystem& lights,
                       CollisionWorld& collisions);
} // namespace bb