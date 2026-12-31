#pragma once

#include <bb/Config.h>
#include <bb/SceneObject.h>

#include <memory>

namespace bb
{
// Height-field seabed with dunes, rock ridges, two deep trenches and flat pads
// reserved for the five city zones. Also owns its rendered oph::Mesh.
class Terrain
{
public:
    Terrain();

    float HeightAt(float x, float z) const;
    glm::vec3 NormalAt(float x, float z) const;
    float TrenchMask(float x, float z) const;
    bool IsSteep(float x, float z) const { return NormalAt(x, z).y < 0.62f; }
    bool InsideBounds(float x, float z) const;

    const SceneObject& Object() const { return *object_; }
    SceneObject& Object() { return *object_; }

private:
    geometry::MeshData BuildMesh() const;
    std::unique_ptr<SceneObject> object_;
};
} // namespace bb
