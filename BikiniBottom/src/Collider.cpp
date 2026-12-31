#include <bb/Collider.h>

#include <algorithm>

namespace bb
{
namespace
{
bool AabbIntersectsSphere(const Collider& box, const Collider& sphere)
{
    const glm::vec3 closest = glm::clamp(sphere.center, box.Min(), box.Max());
    const glm::vec3 delta = sphere.center - closest;
    return glm::dot(delta, delta) <= sphere.radius * sphere.radius;
}
} // namespace

bool Intersects(const Collider& a, const Collider& b)
{
    if (!a.enabled || !b.enabled)
    {
        return false;
    }
    if (a.shape == ColliderShape::AABB && b.shape == ColliderShape::AABB)
    {
        const glm::vec3 delta = glm::abs(a.center - b.center);
        const glm::vec3 sum = a.halfExtents + b.halfExtents;
        return delta.x <= sum.x && delta.y <= sum.y && delta.z <= sum.z;
    }
    if (a.shape == ColliderShape::Sphere && b.shape == ColliderShape::Sphere)
    {
        const float r = a.radius + b.radius;
        return glm::dot(a.center - b.center, a.center - b.center) <= r * r;
    }
    return (a.shape == ColliderShape::AABB) ? AabbIntersectsSphere(a, b) : AabbIntersectsSphere(b, a);
}

bool ContainsPoint(const Collider& c, const glm::vec3& point)
{
    if (!c.enabled)
    {
        return false;
    }
    if (c.shape == ColliderShape::AABB)
    {
        const glm::vec3 d = glm::abs(point - c.center);
        return d.x <= c.halfExtents.x && d.y <= c.halfExtents.y && d.z <= c.halfExtents.z;
    }
    return glm::dot(point - c.center, point - c.center) <= c.radius * c.radius;
}
} // namespace bb
