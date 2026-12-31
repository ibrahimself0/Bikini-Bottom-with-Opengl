#pragma once

#include <bb/SceneObject.h>

#include <memory>

namespace bb
{
class Terrain;

// Hand-modelled demo submarine patrolling the central basin. It gives the
// Driver's Seat camera a moving platform until the Harbor zone adds its fleet.
class PatrolVehicle
{
public:
    PatrolVehicle();

    void Update(float dt, const Terrain& terrain);
    const SceneObject& Hull() const { return *hull_; }
    const SceneObject& Dome() const { return *dome_; }
    const SceneObject& Propeller() const { return *propeller_; }

    glm::vec3 Position() const { return position_; }
    glm::vec3 Forward() const { return forward_; }
    glm::vec3 EyePosition() const;

private:
    std::unique_ptr<SceneObject> hull_;
    std::unique_ptr<SceneObject> dome_;
    std::unique_ptr<SceneObject> propeller_;
    glm::vec3 position_{ 0.0f, 8.0f, 0.0f };
    glm::vec3 forward_{ 0.0f, 0.0f, 1.0f };
    float angle_ = 0.0f;
    float elapsed_ = 0.0f;
};
} // namespace bb
