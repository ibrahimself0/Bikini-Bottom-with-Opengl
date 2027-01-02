#pragma once

#include <bb/Geometry.h>
#include <bb/HouseBuilders.h>

#include <glm/vec3.hpp>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;
struct SceneObject;

struct ParkBuckets
{
    geometry::MeshData ground;
    geometry::MeshData structure;
    geometry::MeshData accent;
    geometry::MeshData wood;
    geometry::MeshData metal;
    geometry::MeshData glass;
    geometry::MeshData glow;
    geometry::MeshData spongebob;
};

struct ParkBasis
{
    glm::vec3 anchor{ 0.0f };
    float yawDeg = 0.0f;
    float scale = 1.0f;
};

void BuildParkPad(const ParkBasis& basis, ParkBuckets& buckets);
void BuildFerrisWheel(const ParkBasis& basis, ParkBuckets& buckets, float spinRad = 0.0f);
void BuildDropTower(const ParkBasis& basis, ParkBuckets& buckets);
void BuildCarousel(const ParkBasis& basis, ParkBuckets& buckets);
void BuildSwanSpinner(const ParkBasis& basis, ParkBuckets& buckets);
void BuildBumperArena(const ParkBasis& basis, ParkBuckets& buckets);
void BuildCircusTent(const ParkBasis& basis, ParkBuckets& buckets);
void BuildStallRow(const ParkBasis& basis, ParkBuckets& buckets);
void BuildParkProps(const ParkBasis& basis, ParkBuckets& buckets);
} // namespace bb