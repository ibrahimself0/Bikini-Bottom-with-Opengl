#pragma once

#include <bb/Geometry.h>
#include <bb/SceneObject.h>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;

struct HouseBasis
{
    glm::vec3 anchor{ 0.0f };
    glm::vec3 front{ 0.0f, 0.0f, 1.0f }; // Faces Main Road (-NorthNormal)
    glm::vec3 right{ 1.0f, 0.0f, 0.0f };
    glm::vec3 up{ 0.0f, 1.0f, 0.0f };
    float yawDeg = 0.0f;
    float scale = 0.62f;
};

struct HouseBuckets
{
    geometry::MeshData rock;
    geometry::MeshData wood;
    geometry::MeshData coral;
    geometry::MeshData metal;
    geometry::MeshData pineappleBody;
    geometry::MeshData glass;
    geometry::MeshData glow;
};

namespace house_detail
{
glm::vec2 MainDir();
glm::vec2 NorthNormal();
glm::vec2 PointOnMain(float s);
HouseBasis MakeHouseBasis(const glm::vec2& xz, float scale = 0.62f);

void AppendBasisBox(geometry::MeshData& mesh, const glm::vec3& center,
                    const glm::vec3& right, const glm::vec3& up, const glm::vec3& front,
                    const glm::vec3& half, const glm::vec3& color, float uvTile = 2.0f);
void AppendBeam(geometry::MeshData& mesh, const glm::vec3& a, const glm::vec3& b,
                float thickness, const glm::vec3& color);
void AddHouseCollider(CollisionWorld& collisions, const glm::vec3& center,
                      const glm::vec3& halfExtents, const char* tag);
} // namespace house_detail
} // namespace bb