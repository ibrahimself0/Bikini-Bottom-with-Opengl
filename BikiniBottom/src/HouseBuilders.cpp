#include <bb/HouseBuilders.h>

#include <bb/CollisionWorld.h>

#include <algorithm>
#include <cmath>

namespace bb::house_detail
{
glm::vec2 MainDir()
{
    static const glm::vec2 dir = glm::normalize(glm::vec2(125.0f, -97.2f));
    return dir;
}

glm::vec2 NorthNormal()
{
    const glm::vec2 d = MainDir();
    return { d.y, -d.x };
}

glm::vec2 PointOnMain(float s)
{
    return MainDir() * s;
}

HouseBasis MakeHouseBasis(const glm::vec2& xz,float scale)
{
    const glm::vec2 north = NorthNormal();
    const glm::vec3 front = glm::normalize(glm::vec3(-north.x, 0.0f, -north.y));
    const glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front));
    const float yawRad = std::atan2(front.x, front.z);
    return HouseBasis{ { xz.x, 0.0f, xz.y }, front, right, { 0.0f, 1.0f, 0.0f },
                      glm::degrees(yawRad), scale };
}

void AppendBasisBox(geometry::MeshData& mesh, const glm::vec3& center,
                    const glm::vec3& right, const glm::vec3& up, const glm::vec3& front,
                    const glm::vec3& half, const glm::vec3& color, float uvTile)
{
    const glm::vec3 r = right * half.x;
    const glm::vec3 u = up * half.y;
    const glm::vec3 f = front * half.z;
    const glm::vec2 uv{ 1.0f / uvTile, 1.0f / uvTile };

    geometry::AppendFace(mesh, center - r - u + f, center + r - u + f,
                         center + r + u + f, center - r + u + f, front, color, uv);
    geometry::AppendFace(mesh, center + r - u - f, center - r - u - f,
                         center - r + u - f, center + r + u - f, -front, color, uv);
    geometry::AppendFace(mesh, center + r - u + f, center + r - u - f,
                         center + r + u - f, center + r + u + f, right, color, uv);
    geometry::AppendFace(mesh, center - r - u - f, center - r - u + f,
                         center - r + u + f, center - r + u - f, -right, color, uv);
    geometry::AppendFace(mesh, center - r + u + f, center + r + u + f,
                         center + r + u - f, center - r + u - f, up, color, uv);
    geometry::AppendFace(mesh, center - r - u - f, center + r - u - f,
                         center + r - u + f, center - r - u + f, -up, color, uv);
}

void AppendBeam(geometry::MeshData& mesh, const glm::vec3& a, const glm::vec3& b,
                float thickness, const glm::vec3& color)
{
    const glm::vec3 delta = b - a;
    const float length = glm::length(delta);
    if (length < 1.0e-4f)
    {
        return;
    }
    const glm::vec3 front = delta / length;
    glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front);
    if (glm::length(right) < 0.01f)
    {
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    }
    right = glm::normalize(right);
    const glm::vec3 up = glm::normalize(glm::cross(front, right));
    AppendBasisBox(mesh, (a + b) * 0.5f, right, up, front,
                   { thickness * 0.5f, thickness * 0.5f, length * 0.5f }, color, 1.0f);
}

void AddHouseCollider(CollisionWorld& collisions, const glm::vec3& center,
                      const glm::vec3& halfExtents, const char* tag)
{
    Collider c;
    c.shape = ColliderShape::AABB;
    c.center = center;
    c.halfExtents = halfExtents;
    c.radius = std::max(halfExtents.x, halfExtents.z);
    c.tag = tag;
    collisions.Add(c);
}
} // namespace bb::house_detail