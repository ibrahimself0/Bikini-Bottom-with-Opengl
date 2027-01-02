#pragma once

#include <bb/HouseBuilders.h>

#include <glm/vec3.hpp>

namespace bb
{
struct DiverTreeSpec
{
    glm::vec3 anchor{ 0.0f };
    glm::vec3 front{ 0.0f, 0.0f, 1.0f };
    float scale = 1.0f;
    int seed = 1;
};

void BuildDiverTree(const DiverTreeSpec& spec, HouseBuckets& buckets);
} // namespace bb