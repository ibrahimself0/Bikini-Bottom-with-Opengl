#include <bb/CollisionWorld.h>
#include <bb/Config.h>
#include <bb/Terrain.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bb
{
namespace
{
constexpr float kCellSize = 10.0f;

std::int64_t CellKey(int cx, int cy, int cz)
{
    return (static_cast<std::int64_t>(cy + 64) << 20)
         | (static_cast<std::int64_t>(cx + 512) << 10)
         | static_cast<std::int64_t>(cz + 512);
}

void PushOutAABB(glm::vec3& pos, float radius, float height, const Collider& box)
{
    const float boxMinY = box.Min().y;
    const float boxMaxY = box.Max().y;
    if (pos.y >= boxMaxY - 0.0001f || pos.y + height <= boxMinY + 0.0001f)
    {
        return;
    }

    const glm::vec3 boxMin = box.Min();
    const glm::vec3 boxMax = box.Max();
    const float cx = glm::clamp(pos.x, boxMin.x, boxMax.x);
    const float cz = glm::clamp(pos.z, boxMin.z, boxMax.z);
    const float dx = pos.x - cx;
    const float dz = pos.z - cz;
    const float dist2 = dx * dx + dz * dz;
    if (dist2 > radius * radius)
    {
        return;
    }

    glm::vec3 horizontalNormal{ 0.0f };
    float penHorizontal = 0.0f;
    if (dist2 > 1.0e-8f)
    {
        const float dist = std::sqrt(dist2);
        horizontalNormal = { dx / dist, 0.0f, dz / dist };
        penHorizontal = radius - dist;
    }
    else
    {
        const float penX = box.halfExtents.x + radius - std::abs(pos.x - box.center.x);
        const float penZ = box.halfExtents.z + radius - std::abs(pos.z - box.center.z);
        if (penX <= penZ)
        {
            horizontalNormal = { pos.x >= box.center.x ? 1.0f : -1.0f, 0.0f, 0.0f };
            penHorizontal = penX;
        }
        else
        {
            horizontalNormal = { 0.0f, 0.0f, pos.z >= box.center.z ? 1.0f : -1.0f };
            penHorizontal = penZ;
        }
    }

    const float penUp = boxMaxY - pos.y;
    const float penDown = (pos.y + height) - boxMinY;

    if (penUp <= penHorizontal && penUp <= penDown)
    {
        pos.y += penUp;
    }
    else if (penDown <= penHorizontal && penDown <= penUp)
    {
        pos.y -= penDown;
    }
    else
    {
        pos.x += horizontalNormal.x * penHorizontal;
        pos.z += horizontalNormal.z * penHorizontal;
    }
}

void PushOutSphere(glm::vec3& pos, float radius, float height, const Collider& sphere)
{
    const float segMinY = pos.y + radius;
    const float segMaxY = pos.y + height - radius;
    const float closestY = glm::clamp(sphere.center.y, segMinY, std::max(segMinY, segMaxY));
    const glm::vec3 onSegment{ pos.x, closestY, pos.z };
    const glm::vec3 delta = onSegment - sphere.center;
    const float minDist = radius + sphere.radius;
    const float dist2 = glm::dot(delta, delta);
    if (dist2 >= minDist * minDist)
    {
        return;
    }
    if (dist2 > 1.0e-8f)
    {
        pos += glm::normalize(delta) * (minDist - std::sqrt(dist2));
    }
    else
    {
        pos.x += minDist;
    }
}

void AppendEdgeBox(geometry::MeshData& mesh, const glm::vec3& a, const glm::vec3& b, float thickness)
{
    const glm::vec3 half{thickness * 0.5f};
    const glm::vec3 min{ std::min(a.x, b.x) - half.x, std::min(a.y, b.y) - half.y, std::min(a.z, b.z) - half.z };
    const glm::vec3 max{ std::max(a.x, b.x) + half.x, std::max(a.y, b.y) + half.y, std::max(a.z, b.z) + half.z };
    geometry::AppendBox(mesh, min, max, { 0.25f, 1.0f, 0.45f }, 1.0f);
}
} // namespace

int CollisionWorld::Add(const Collider& collider)
{
    const int id = static_cast<int>(colliders_.size());
    colliders_.push_back(collider);
    IndexCollider(id, collider);
    return id;
}

const Collider* CollisionWorld::Get(int id) const
{
    if (id < 0 || static_cast<std::size_t>(id) >= colliders_.size())
    {
        return nullptr;
    }
    return &colliders_[static_cast<std::size_t>(id)];
}

void CollisionWorld::IndexCollider(int id, const Collider& c)
{
    if (!c.enabled)
    {
        return;
    }
    const glm::vec3 support = c.SupportRadius();
    const glm::vec3 min = (c.center - support) / kCellSize;
    const glm::vec3 max = (c.center + support) / kCellSize;
    for (int iz = static_cast<int>(std::floor(min.z)); iz <= static_cast<int>(std::floor(max.z)); ++iz)
    {
        for (int iy = static_cast<int>(std::floor(min.y)); iy <= static_cast<int>(std::floor(max.y)); ++iy)
        {
            for (int ix = static_cast<int>(std::floor(min.x)); ix <= static_cast<int>(std::floor(max.x)); ++ix)
            {
                grid_[CellKey(ix, iy, iz)].push_back(id);
            }
        }
    }
}

std::vector<int> CollisionWorld::QueryBroadphase(const glm::vec3& min, const glm::vec3& max) const
{
    std::vector<int> result;
    for (int iz = static_cast<int>(std::floor(min.z / kCellSize)); iz <= static_cast<int>(std::floor(max.z / kCellSize)); ++iz)
    {
        for (int iy = static_cast<int>(std::floor(min.y / kCellSize)); iy <= static_cast<int>(std::floor(max.y / kCellSize)); ++iy)
        {
            for (int ix = static_cast<int>(std::floor(min.x / kCellSize)); ix <= static_cast<int>(std::floor(max.x / kCellSize)); ++ix)
            {
                const auto it = grid_.find(CellKey(ix, iy, iz));
                if (it == grid_.end())
                {
                    continue;
                }
                for (int id : it->second)
                {
                    result.push_back(id);
                }
            }
        }
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

bool CollisionWorld::Overlaps(const Collider& probe, std::vector<int>* hits) const
{
    const glm::vec3 support = probe.SupportRadius();
    const auto candidates = QueryBroadphase(probe.center - support, probe.center + support);
    bool any = false;
    for (int id : candidates)
    {
        const Collider& other = colliders_[static_cast<std::size_t>(id)];
        if (Intersects(probe, other))
        {
            any = true;
            if (hits)
            {
                hits->push_back(id);
            }
        }
    }
    return any;
}

glm::vec3 CollisionWorld::ResolveCapsule(const glm::vec3& current, const glm::vec3& desired,
                                         float radius, float height,
                                         const Terrain& terrain, bool& grounded) const
{
    grounded = false;
    glm::vec3 pos = desired;

    for (int iteration = 0; iteration < 3; ++iteration)
    {
        const glm::vec3 sweptMin{ std::min(current.x, pos.x) - radius - 1.0f,
                                  std::min(current.y, pos.y) - 1.0f,
                                  std::min(current.z, pos.z) - radius - 1.0f };
        const glm::vec3 sweptMax{ std::max(current.x, pos.x) + radius + 1.0f,
                                  std::max(current.y, pos.y) + height + 1.0f,
                                  std::max(current.z, pos.z) + radius + 1.0f };
        const auto candidates = QueryBroadphase(sweptMin, sweptMax);

        for (int id : candidates)
        {
            const Collider& c = colliders_[static_cast<std::size_t>(id)];
            if (!c.enabled)
            {
                continue;
            }
            if (c.shape == ColliderShape::AABB)
            {
                PushOutAABB(pos, radius, height, c);
            }
            else
            {
                PushOutSphere(pos, radius, height, c);
            }
        }

        // Seabed floor and steep-slope response.
        const float floor = terrain.HeightAt(pos.x, pos.z);
        if (pos.y <= floor + 0.02f)
        {
            pos.y = floor;
            grounded = true;
        }
        const glm::vec3 normal = terrain.NormalAt(pos.x, pos.z);
        if (normal.y < 0.62f && pos.y < floor + 2.0f)
        {
            const glm::vec2 push{ normal.x, normal.z };
            const float len = glm::length(push);
            if (len > 0.001f)
            {
                const float strength = (0.62f - normal.y) * 1.8f;
                pos.x += push.x / len * strength;
                pos.z += push.y / len * strength;
            }
        }
    }

    // Keep the explorer inside the world and below the water surface.
    const float limit = kWorldHalfSize - 2.0f;
    pos.x = glm::clamp(pos.x, -limit, limit);
    pos.z = glm::clamp(pos.z, -limit, limit);
    pos.y = glm::clamp(pos.y, kAbyssY + 0.2f, kWaterSurfaceY - height - 0.5f);
    return pos;
}

geometry::MeshData CollisionWorld::DebugWireframe(float thickness) const
{
    geometry::MeshData mesh;
    for (const Collider& c : colliders_)
    {
        if (!c.enabled)
        {
            continue;
        }
        const glm::vec3 min = c.center - c.SupportRadius();
        const glm::vec3 max = c.center + c.SupportRadius();
        const glm::vec3 corners[8] = {
            { min.x, min.y, min.z }, { max.x, min.y, min.z },
            { max.x, min.y, max.z }, { min.x, min.y, max.z },
            { min.x, max.y, min.z }, { max.x, max.y, min.z },
            { max.x, max.y, max.z }, { min.x, max.y, max.z }
        };
        static const int edges[12][2] = {
            { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
            { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
            { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
        };
        for (const auto& edge : edges)
        {
            AppendEdgeBox(mesh, corners[edge[0]], corners[edge[1]], thickness);
        }
    }
    return mesh;
}
} // namespace bb
