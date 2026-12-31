#include <bb/World.h>
#include <bb/CameraRig.h>
#include <bb/Config.h>
#include <bb/Geometry.h>
#include <bb/MathUtils.h>

#include <cmath>

namespace bb
{
namespace
{
class SwayingPlant : public SceneObject
{
public:
    SwayingPlant(geometry::MeshData data, Material material, glm::vec3 position, float phase)
        : SceneObject(std::move(data), std::move(material), position, "Seaweed Cluster"),
          phase_(phase)
    {
    }

    void Update(float dt) override
    {
        elapsed_ += dt;
        rotation.z = std::sin(elapsed_ * 1.4f + phase_) * 6.5f;
        rotation.x = std::cos(elapsed_ * 1.1f + phase_) * 4.0f;
    }

private:
    float phase_ = 0.0f;
    float elapsed_ = 0.0f;
};
} // namespace

World::World()
{
    textures_.LoadAll();
    BuildDecorations();
    BuildZoneBeacons();
    vehicle_.Update(0.0f, terrain_);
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

void World::BuildDecorations()
{
    // Rocky outcrops and boulders placed deterministically outside the flat
    // zone pads and central corridors.
    for (int i = 0; i < 48; ++i)
    {
        const float angle = 6.2831853f * math::Hash2(i, 1, 101)
                          + 0.15f * math::Hash2(i, 2, 103);
        const float radius = 24.0f + 95.0f * math::Hash2(i, 3, 107);
        const float x = std::cos(angle) * radius;
        const float z = std::sin(angle) * radius;
        if (terrain_.IsSteep(x, z) || terrain_.TrenchMask(x, z) > 0.35f)
        {
            continue;
        }
        bool blocked = false;
        for (const ZoneInfo& zone : Zones())
        {
            if (glm::length(glm::vec2(x, z) - zone.center) < zone.radius * 0.85f)
            {
                blocked = true;
                break;
            }
        }
        if (blocked)
        {
            continue;
        }

        const float size = 1.4f + 3.2f * math::Hash2(i, 5, 109);
        const glm::vec3 center{ x, terrain_.HeightAt(x, z) + size * 0.35f, z };
        auto rock = std::make_unique<SceneObject>(
            geometry::MakeRock(center, { size * 1.3f, size * 0.85f, size * 1.15f }, i * 13 + 5,
                               { 0.90f, 0.94f, 1.0f }),
            materials::Rock(), glm::vec3(0.0f), "Seabed Boulder " + std::to_string(i));
        Collider c;
        c.shape = ColliderShape::Sphere;
        c.center = center;
        c.radius = size * 1.1f;
        c.tag = rock->name;
        rock->colliderId = collisions_.Add(c);
        opaqueObjects_.push_back(std::move(rock));
    }

    // Swaying seaweed clusters near the rocks and plaza rim.
    for (int i = 0; i < 55; ++i)
    {
        const float angle = 6.2831853f * math::Hash2(i, 11, 211);
        const float radius = 16.0f + 102.0f * math::Hash2(i, 13, 223);
        const float x = std::cos(angle) * radius;
        const float z = std::sin(angle) * radius;
        if (terrain_.IsSteep(x, z))
        {
            continue;
        }
        geometry::MeshData blades;
        const int count = 3 + static_cast<int>(math::Hash2(i, 17, 227) * 4.0f);
        for (int b = 0; b < count; ++b)
        {
            const float bx = (math::Hash2(i, b + 31, 229) - 0.5f) * 1.6f;
            const float bz = (math::Hash2(i, b + 61, 233) - 0.5f) * 1.6f;
            const float h = 2.4f + 3.0f * math::Hash2(i, b + 91, 239);
            geometry::AppendCylinder(blades, { bx, h * 0.5f, bz }, 0.22f, 0.05f,
                                     h, 7, { 0.85f, 1.0f, 0.85f }, false, false);
        }
        auto plant = std::make_unique<SwayingPlant>(std::move(blades), materials::Seaweed(),
                                                    glm::vec3(x, terrain_.HeightAt(x, z), z),
                                                    math::Hash2(i, 19, 241) * 6.2831853f);
        animatedObjects_.push_back(plant.get());
        opaqueObjects_.push_back(std::move(plant));
    }

    // Low coral ring marking the central plaza where paths to all zones meet.
    geometry::MeshData ring;
    for (int i = 0; i < 24; ++i)
    {
        const float angle = 6.2831853f * static_cast<float>(i) / 24.0f;
        const glm::vec3 center{ std::cos(angle) * 11.5f, 0.55f, std::sin(angle) * 11.5f };
        geometry::AppendRock(ring, center, { 0.75f, 0.65f, 0.75f }, i + 500,
                             { 1.0f, 0.85f, 0.90f });
    }
    auto coralRing = std::make_unique<SceneObject>(std::move(ring), materials::Coral(),
                                                   glm::vec3(0.0f), "Central Plaza Coral Ring");
    opaqueObjects_.push_back(std::move(coralRing));
}

void World::BuildZoneBeacons()
{
    for (const ZoneInfo& zone : Zones())
    {
        const float bx = zone.center.x + zone.radius * 0.72f;
        const float bz = zone.center.y;
        const float by = terrain_.HeightAt(bx, bz);

        geometry::MeshData post;
        geometry::AppendCylinder(post, { 0.0f, 3.5f, 0.0f }, 0.24f, 0.20f, 7.0f, 10,
                                 { 0.85f, 0.88f, 0.92f });
        geometry::AppendCylinder(post, { 0.0f, 0.25f, 0.0f }, 0.85f, 0.65f, 0.5f, 12,
                                 { 0.70f, 0.74f, 0.80f });
        geometry::AppendSphere(post, { 0.0f, 7.4f, 0.0f }, 0.75f, 8, 12, zone.accent);
        auto beacon = std::make_unique<SceneObject>(
            std::move(post), materials::Glow(zone.accent, 0.45f),
            glm::vec3(bx, by, bz), std::string("Beacon: ") + zone.name);
        Collider c;
        c.shape = ColliderShape::Sphere;
        c.center = { bx, by + 3.5f, bz };
        c.radius = 0.9f;
        c.tag = beacon->name;
        beacon->colliderId = collisions_.Add(c);
        opaqueObjects_.push_back(std::move(beacon));
    }
}

void World::Update(float dt)
{
    atmosphere_.Update(dt, glm::vec3(0.0f, 20.0f, 0.0f));
    vehicle_.Update(dt, terrain_);
    for (SceneObject* object : animatedObjects_)
    {
        object->Update(dt);
    }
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

    std::vector<const SceneObject*> opaque;
    opaque.reserve(opaqueObjects_.size() + 3);
    for (const auto& object : opaqueObjects_)
    {
        opaque.push_back(object.get());
    }
    opaque.push_back(&terrain_.Object());
    opaque.push_back(&vehicle_.Hull());
    opaque.push_back(&vehicle_.Propeller());
    renderer_.DrawObjects(opaque, textures_);

    // Every transparent object (including zone windows/doors/glass) is sorted and
    // drawn together so alpha blending order stays correct across the whole scene.
    std::vector<const SceneObject*> transparent;
    transparent.reserve(transparentObjects_.size() + 3);
    for (const auto& object : transparentObjects_)
    {
        transparent.push_back(object.get());
    }
    transparent.push_back(&atmosphere_.Bubbles());
    transparent.push_back(&vehicle_.Dome());
    transparent.push_back(&atmosphere_.LightShafts());
    renderer_.DrawTransparent(transparent, cameraPosition, textures_);
    renderer_.DrawWaterSurface(atmosphere_.Surface(), textures_);

    if (colliderDebugVisible_)
    {
        renderer_.DrawDebugMesh(*colliderDebug_, textures_);
    }
    renderer_.EndFrame();
    mapOverlay_.Render(textures_.Get("map"), cameraPosition, cameraRig.Forward(), aspect, time);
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
