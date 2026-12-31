#pragma once

#include <bb/Geometry.h>
#include <bb/Material.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <string>

#include <oph/Mesh.h>

namespace bb
{
// Base renderable / scene entity. Zones derive from this (e.g. Building,
// Vehicle, Attraction) and add their own animation and interaction behaviour.
class SceneObject
{
public:
    SceneObject() = default;
    explicit SceneObject(geometry::MeshData data, Material material = {},
                         glm::vec3 position = { 0.0f, 0.0f, 0.0f },
                         std::string name = "SceneObject");
    virtual ~SceneObject() = default;

    SceneObject(const SceneObject&) = delete;
    SceneObject& operator=(const SceneObject&) = delete;
    SceneObject(SceneObject&&) noexcept = default;
    SceneObject& operator=(SceneObject&&) noexcept = default;

    virtual void Update(float /*dt*/) {}
    virtual void Interact() {}

    void SetMesh(geometry::MeshData data);
    bool HasMesh() const { return mesh_ != nullptr && mesh_->IsValid(); }
    oph::Mesh& Mesh() { return *mesh_; }
    const oph::Mesh& Mesh() const { return *mesh_; }

    glm::mat4 ModelMatrix() const;
    glm::vec3 Position() const { return position; }

    Material material;
    glm::vec3 position{ 0.0f };
    glm::vec3 rotation{ 0.0f }; // degrees on X, Y, Z
    glm::vec3 scale{ 1.0f };
    bool visible = true;
    int colliderId = -1;        // optional handle into CollisionWorld
    std::string name;

private:
    std::unique_ptr<oph::Mesh> mesh_;
};
} // namespace bb
