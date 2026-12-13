#pragma once

#include <glm/glm.hpp>

namespace oph
{
// Interleaved vertex layout shared by Mesh and every shader in this library.
// Attribute locations:
//   0 -> position (vec3)
//   1 -> normal   (vec3)
//   2 -> texCoord (vec2)
//   3 -> color    (vec3)
struct Vertex
{
    glm::vec3 position{ 0.0f };
    glm::vec3 normal{ 0.0f, 0.0f, 1.0f };
    glm::vec2 texCoord{ 0.0f };
    glm::vec3 color{ 1.0f };
};
} // namespace oph
