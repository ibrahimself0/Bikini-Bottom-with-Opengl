#pragma once

#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;

class Zone3ReefPark
{
public:
    Zone3ReefPark(LightSystem& lights, CollisionWorld& collisions);

    void Update(float dt);

    const std::vector<std::unique_ptr<SceneObject>>& Objects() const { return objects_; }

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
    float animTime_ = 0.0f;
};
} // namespace bb