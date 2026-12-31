#pragma once

#include <bb/SceneObject.h>

#include <memory>

namespace bb
{
class Terrain;

// Terrain-conforming road network that divides the world into the five city
// sectors: a central roundabout, a ring boulevard, five avenues leading to the
// zone anchors, and five boundary roads along the bisectors between sectors.
class Roads
{
public:
    Roads() = default;
    explicit Roads(const Terrain& terrain);

    const SceneObject& Pavement() const { return *pavement_; }
    const SceneObject& Markings() const { return *markings_; }

private:
    std::unique_ptr<SceneObject> pavement_;
    std::unique_ptr<SceneObject> markings_;
};
} // namespace bb
