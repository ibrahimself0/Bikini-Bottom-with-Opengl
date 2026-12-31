#pragma once

#include <glm/glm.hpp>

namespace bb
{
class CollisionWorld;
class Terrain;

// Simple underwater rigid body: gravity/buoyancy, quadratic-ish water drag and
// collision-resolved movement for the Free Roam explorer (and future props).
struct PhysicsBody
{
    glm::vec3 position{ 0.0f, 4.0f, 22.0f };
    glm::vec3 velocity{ 0.0f };
    float radius = 0.75f;
    float height = 2.0f;
    float mass = 1.0f;
    float buoyancy = 0.92f; // fraction of gravity canceled by seawater
    float drag = 2.6f;
    float gravity = 9.8f;
    bool grounded = false;
};

class PhysicsSystem
{
public:
    // `moveDirection` is in world space (may include a Y component for diving).
    void Step(PhysicsBody& body, const glm::vec3& moveDirection, float moveSpeed,
              float dt, const CollisionWorld& world, const Terrain& terrain) const;
};
} // namespace bb
