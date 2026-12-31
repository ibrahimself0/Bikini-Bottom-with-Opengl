#pragma once

#include <glm/glm.hpp>

#include <string>

namespace bb
{
enum class ColliderShape { AABB, Sphere };

// Static collision volume attached either to the world or to a SceneObject.
struct Collider
{
    ColliderShape shape = ColliderShape::AABB;
    glm::vec3 center{ 0.0f };
    glm::vec3 halfExtents{ 1.0f }; // AABB
    float radius = 1.0f;           // Sphere
    bool enabled = true;
    int objectId = -1;
    std::string tag;

    glm::vec3 Min() const { return center - halfExtents; }
    glm::vec3 Max() const { return center + halfExtents; }
    glm::vec3 SupportRadius() const
    {
        return (shape == ColliderShape::AABB) ? halfExtents : glm::vec3(radius);
    }
};

bool Intersects(const Collider& a, const Collider& b);
bool ContainsPoint(const Collider& c, const glm::vec3& point);
} // namespace bb
