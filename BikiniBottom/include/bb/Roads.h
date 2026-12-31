#pragma once

#include <bb/SceneObject.h>

#include <memory>

namespace bb
{
class Terrain;

// Flat, seamlessly connected road network for the Bikini Bottom layout:
//   * diagonal Main Road (SW -> NE) with a northern spur to the rocket pad and
//     a southern branch to the harbor,
//   * residential turnoffs along the north side of the main road,
//   * Zone 2 side street and southern vendor/service road,
//   * Zone 3 park entrance path winding east,
//   * Zone 4 harbor boardwalk, pier deck and plaza approaches,
//   * continuous world-space slate asphalt, off-white dashed centerlines, white
//     zebra crosswalks, dark outlines with light-gray curbs trimmed at every
//     junction, and ground-level sand lapping over the outer edges.
class Roads
{
public:
    Roads() = default;
    explicit Roads(const Terrain& terrain);

    const SceneObject& Pavement() const { return *pavement_; }
    const SceneObject& Markings() const { return *markings_; }
    const SceneObject& SandEdges() const { return *sandEdges_; }

private:
    std::unique_ptr<SceneObject> pavement_;
    std::unique_ptr<SceneObject> markings_;
    std::unique_ptr<SceneObject> sandEdges_;
};
} // namespace bb
