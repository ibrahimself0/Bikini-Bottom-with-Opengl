#pragma once

#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;

// Zone 2: the Krusty Krab and Chum Bucket across the Zone 2 side street,
// with a row of vendor stalls along the southern boardwalk.
// Requirements: the Krusty Krab and Chum Bucket across the Zone 2 side
// street, with vendor stalls along the southern boardwalk.
// Textures for the two restaurant nameplates are baked by
// tools/generate_nameplates.py.
class Zone2KrustyKrab
{
public:
    Zone2KrustyKrab(LightSystem& lights, CollisionWorld& collisions);

    const std::vector<std::unique_ptr<SceneObject>>& Objects() const { return objects_; }

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
};
} // namespace bb
