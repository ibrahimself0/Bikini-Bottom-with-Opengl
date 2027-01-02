#pragma once

#include <bb/HouseBuilders.h>

#include <glm/vec2.hpp>

namespace bb
{
struct RockLineSpec
{
    glm::vec2 startXZ{ 0.0f };
    glm::vec2 endXZ{ 0.0f };
    float spacing = 1.65f;
    float lateralJitter = 0.28f;
    glm::vec3 baseScale{ 0.78f, 0.58f, 0.72f };
    int seed = 1;
};

void AppendRockLine(geometry::MeshData& mesh, const RockLineSpec& spec);
} // namespace bb