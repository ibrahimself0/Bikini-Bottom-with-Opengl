#include <bb/World.h>
#include <bb/CameraRig.h>

namespace bb
{
World::World()
    : roads_(terrain_),
      zone1_(lights_, collisions_),
      zone2_(lights_, collisions_),
      zone3_(lights_, collisions_)
{
    textures_.LoadAll();
}

void World::AddObject(std::unique_ptr<SceneObject> object, bool transparent, bool collider)
{
    if (!object)
    {
        return;
    }
    if (collider)
    {
        Collider c;
        c.center = object->position;
        c.halfExtents = glm::max(object->scale * 0.5f, glm::vec3(0.4f));
        c.radius = glm::max(object->scale.x, object->scale.z) * 0.5f;
        c.objectId = static_cast<int>(opaqueObjects_.size() + transparentObjects_.size());
        c.tag = object->name;
        object->colliderId = collisions_.Add(c);
    }
    if (transparent)
    {
        transparentObjects_.push_back(std::move(object));
    }
    else
    {
        opaqueObjects_.push_back(std::move(object));
    }
}

void World::Update(float dt)
{
    atmosphere_.Update(dt, glm::vec3(0.0f, 20.0f, 0.0f));
    zone1_.Update(dt);
    zone3_.Update(dt);
}

void World::Render(const CameraRig& cameraRig, float aspect, float time)
{
    const glm::vec3 cameraPosition = cameraRig.Position();
    renderer_.BeginFrame(cameraRig.View(), cameraRig.Projection(aspect),
                         cameraPosition, time, lights_, textures_);
    if (skyboxEnabled_)
    {
        renderer_.DrawSkybox(textures_.Skybox(), textures_);
    }
    else
    {
        renderer_.DrawBackdrop(atmosphere_.Backdrop(), textures_);
    }

    // Layout scene: flat seabed, connected road network, Zone 1 (residential
    // houses), Zone 2 (Krusty Krab, Chum Bucket and vendor stalls) and Zone 3
    // (Reef Park).
    std::vector<const SceneObject*> opaque;
    opaque.reserve(opaqueObjects_.size() + zone1_.Objects().size()
                   + zone2_.Objects().size() + zone3_.Objects().size() + 4);
    for (const auto& object : opaqueObjects_)
    {
        opaque.push_back(object.get());
    }
    opaque.push_back(&terrain_.Object());
    opaque.push_back(&roads_.Pavement());
    opaque.push_back(&roads_.Markings());
    opaque.push_back(&roads_.SandEdges());
    for (const auto& object : zone1_.Objects())
    {
        if (!object->material.IsTransparent())
        {
            opaque.push_back(object.get());
        }
    }
    for (const auto& object : zone2_.Objects())
    {
        if (!object->material.IsTransparent())
        {
            opaque.push_back(object.get());
        }
    }
    for (const auto& object : zone3_.Objects())
    {
        if (!object->material.IsTransparent())
        {
            opaque.push_back(object.get());
        }
    }
    renderer_.DrawObjects(opaque, textures_);

    // Every transparent object (including zone windows/doors/glass) is sorted and
    // drawn together so alpha blending order stays correct across the whole scene.
    std::vector<const SceneObject*> transparent;
    transparent.reserve(transparentObjects_.size() + zone1_.Objects().size()
                        + zone2_.Objects().size() + zone3_.Objects().size() + 2);
    for (const auto& object : transparentObjects_)
    {
        transparent.push_back(object.get());
    }
    for (const auto& object : zone1_.Objects())
    {
        if (object->material.IsTransparent())
        {
            transparent.push_back(object.get());
        }
    }
    for (const auto& object : zone2_.Objects())
    {
        if (object->material.IsTransparent())
        {
            transparent.push_back(object.get());
        }
    }
    for (const auto& object : zone3_.Objects())
    {
        if (object->material.IsTransparent())
        {
            transparent.push_back(object.get());
        }
    }
    transparent.push_back(&atmosphere_.Bubbles());
    renderer_.DrawTransparent(transparent, cameraPosition, textures_);
    renderer_.DrawWaterSurface(atmosphere_.Surface(), textures_);

    if (colliderDebugVisible_)
    {
        renderer_.DrawDebugMesh(*colliderDebug_, textures_);
    }
    renderer_.EndFrame();
}

void World::ToggleColliderDebug()
{
    colliderDebugVisible_ = !colliderDebugVisible_;
    if (colliderDebugVisible_ || !colliderDebug_)
    {
        colliderDebug_ = std::make_unique<SceneObject>(collisions_.DebugWireframe(),
                                                        Material{}, glm::vec3(0.0f),
                                                        "Collision Debug Wireframe");
    }
}
} // namespace bb