#include <bb/Physics.h>
#include <bb/CollisionWorld.h>
#include <bb/Terrain.h>

#include <algorithm>
#include <cmath>

namespace bb
{
void PhysicsSystem::Step(PhysicsBody& body, const glm::vec3& moveDirection, float moveSpeed,
                         float dt, const CollisionWorld& world, const Terrain& terrain) const
{
    dt = std::clamp(dt, 0.0f, 0.05f);
    if (dt <= 0.0f)
    {
        return;
    }

    const glm::vec3 input = glm::length(moveDirection) > 1.0e-4f
                          ? glm::normalize(moveDirection) * moveSpeed
                          : glm::vec3(0.0f);

    // Responsive underwater thrust plus buoyancy and viscous drag.
    const glm::vec3 thrust = (input - body.velocity) * 7.5f;
    const glm::vec3 buoyancyForce{ 0.0f, -body.gravity * (1.0f - body.buoyancy) * body.mass, 0.0f };
    const glm::vec3 dragForce = -body.velocity * body.drag * body.mass;

    body.velocity += (thrust + buoyancyForce + dragForce) / body.mass * dt;
    if (glm::length(body.velocity) > 28.0f)
    {
        body.velocity = glm::normalize(body.velocity) * 28.0f;
    }

    const glm::vec3 desired = body.position + body.velocity * dt;
    const glm::vec3 resolved = world.ResolveCapsule(body.position, desired,
                                                    body.radius, body.height,
                                                    terrain, body.grounded);

    // Cancel velocity along axes where collision stopped us.
    const glm::vec3 actual = resolved - body.position;
    if (dt > 0.0f)
    {
        const glm::vec3 actualVel = actual / dt;
        if (std::abs(actualVel.x) < std::abs(body.velocity.x) * 0.35f) body.velocity.x *= 0.2f;
        if (std::abs(actualVel.z) < std::abs(body.velocity.z) * 0.35f) body.velocity.z *= 0.2f;
        if (std::abs(actualVel.y) < std::abs(body.velocity.y) * 0.35f) body.velocity.y = 0.0f;
    }
    body.position = resolved;
    if (body.grounded && body.velocity.y < 0.0f)
    {
        body.velocity.y = 0.0f;
    }
}
} // namespace bb
