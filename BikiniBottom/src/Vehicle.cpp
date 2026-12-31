#include <bb/Vehicle.h>
#include <bb/Terrain.h>

#include <cmath>

namespace bb
{
PatrolVehicle::PatrolVehicle()
{
    geometry::MeshData hull;
    // Main yellow hull (ellipsoid aligned along Z).
    geometry::AppendEllipsoid(hull, { 0.0f, 0.0f, 0.0f }, { 1.35f, 1.15f, 3.10f }, 12, 18,
                              { 1.0f, 0.84f, 0.22f });
    // Conning tower and periscope.
    geometry::AppendCylinder(hull, { 0.0f, 1.35f, -0.25f }, 0.62f, 0.50f, 1.35f, 14,
                             { 0.98f, 0.72f, 0.18f });
    geometry::AppendCylinder(hull, { 0.0f, 2.35f, -0.25f }, 0.09f, 0.09f, 0.90f, 10,
                             { 0.80f, 0.82f, 0.86f });
    // Diving fins and rear stabilizers.
    geometry::AppendBox(hull, { -2.35f, -0.12f, -0.55f }, { -1.05f, 0.12f, 0.65f },
                        { 0.95f, 0.66f, 0.18f });
    geometry::AppendBox(hull, { 1.05f, -0.12f, -0.55f }, { 2.35f, 0.12f, 0.65f },
                        { 0.95f, 0.66f, 0.18f });
    geometry::AppendBox(hull, { -0.14f, -1.75f, -2.55f }, { 0.14f, 1.75f, -1.85f },
                        { 0.95f, 0.66f, 0.18f });
    geometry::AppendBox(hull, { -1.65f, -0.14f, -2.55f }, { 1.65f, 0.14f, -1.85f },
                        { 0.95f, 0.66f, 0.18f });
    // Riveted metal trim ring and bow glass dome.
    geometry::AppendTorus(hull, { 0.0f, 0.0f, 1.95f }, 1.12f, 0.11f, 20, 8,
                          { 0.78f, 0.82f, 0.88f });
    hull_ = std::make_unique<SceneObject>(std::move(hull), materials::Flat(glm::vec3(1.0f), 48.0f, 0.08f),
                                          glm::vec3(0.0f), "Demo Patrol Submarine");

    geometry::MeshData prop;
    geometry::AppendCylinder(prop, { 0.0f, 0.0f, 0.0f }, 0.22f, 0.22f, 0.35f, 12,
                             { 0.75f, 0.80f, 0.86f });
    geometry::AppendBox(prop, { -0.95f, -0.09f, -0.06f }, { 0.95f, 0.09f, 0.06f },
                        { 0.95f, 0.84f, 0.35f });
    geometry::AppendBox(prop, { -0.09f, -0.95f, -0.06f }, { 0.09f, 0.95f, 0.06f },
                        { 0.95f, 0.84f, 0.35f });
    propeller_ = std::make_unique<SceneObject>(std::move(prop), materials::Metal(),
                                               glm::vec3(0.0f), "Submarine Propeller");

    geometry::MeshData dome;
    geometry::AppendSphere(dome, { 0.0f, 0.05f, 2.45f }, 0.92f, 10, 16, { 1.0f, 1.0f, 1.0f });
    dome_ = std::make_unique<SceneObject>(std::move(dome), materials::Glass(),
                                          glm::vec3(0.0f), "Submarine Glass Dome");
    dome_->material.alpha = 0.42f;
}

void PatrolVehicle::Update(float dt, const Terrain& terrain)
{
    elapsed_ += dt;
    angle_ += dt * 0.24f;

    const float rx = 22.0f;
    const float rz = 16.0f;
    position_.x = std::cos(angle_) * rx;
    position_.z = std::sin(angle_) * rz;
    const float floor = terrain.HeightAt(position_.x, position_.z);
    position_.y = floor + 9.0f + std::sin(elapsed_ * 0.9f) * 0.75f;

    forward_ = glm::normalize(glm::vec3(-rx * std::sin(angle_), 0.0f, rz * std::cos(angle_)));
    const float yawDegrees = glm::degrees(std::atan2(forward_.x, forward_.z));

    const glm::vec3 tilt{ std::sin(elapsed_ * 0.8f) * 2.0f, yawDegrees, 0.0f };
    hull_->position = position_;
    hull_->rotation = tilt;
    dome_->position = position_;
    dome_->rotation = tilt;
    propeller_->position = position_ - forward_ * 3.15f;
    propeller_->rotation = { 0.0f, yawDegrees, elapsed_ * 520.0f };
}

glm::vec3 PatrolVehicle::EyePosition() const
{
    return position_ + forward_ * 1.10f + glm::vec3(0.0f, 0.55f, 0.0f);
}
} // namespace bb
