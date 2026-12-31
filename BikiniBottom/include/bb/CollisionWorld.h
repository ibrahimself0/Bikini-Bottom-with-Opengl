#pragma once

#include <bb/Collider.h>
#include <bb/Geometry.h>

#include <string>
#include <unordered_map>
#include <vector>

namespace bb
{
class Terrain;

// Static collision registry with capsule-vs-world sliding resolution.
// Zones register their walls, barriers and obstacles here; the player body and
// moving props query it every frame.
class CollisionWorld
{
public:
    int Add(const Collider& collider);
    void Clear() { colliders_.clear(); grid_.clear(); }
    std::size_t Count() const { return colliders_.size(); }
    const std::vector<Collider>& Colliders() const { return colliders_; }
    const Collider* Get(int id) const;

    // Tests a probe volume and returns the indices of overlapping colliders.
    bool Overlaps(const Collider& probe, std::vector<int>* hits = nullptr) const;

    // Resolves a vertical capsule whose feet are at `desired.y` and whose total
    // height is `height` (radius `radius`) against static colliders and terrain.
    // Returns the corrected feet position; sets `grounded` when supported.
    glm::vec3 ResolveCapsule(const glm::vec3& current, const glm::vec3& desired,
                             float radius, float height,
                             const Terrain& terrain, bool& grounded) const;

    // Wireframe box geometry for the P debug toggle.
    geometry::MeshData DebugWireframe(float thickness = 0.06f) const;

private:
    void IndexCollider(int id, const Collider& c);
    std::vector<int> QueryBroadphase(const glm::vec3& min, const glm::vec3& max) const;

    std::vector<Collider> colliders_;
    // Uniform spatial hash (cell size 10 units) for fast broadphase.
    std::unordered_map<std::int64_t, std::vector<int>> grid_;
};
} // namespace bb
