#pragma once

#include <bb/CollisionWorld.h>
#include <bb/LightSystem.h>
#include <bb/MapOverlay.h>
#include <bb/Renderer.h>
#include <bb/SceneObject.h>
#include <bb/Terrain.h>
#include <bb/TextureManager.h>
#include <bb/Vehicle.h>
#include <bb/WaterAtmosphere.h>

#include <memory>
#include <vector>

namespace bb
{
class CameraRig;

// Owns every static/animated object in the foundation world and coordinates
// per-frame updates and rendering. Zones added later register their meshes,
// lights and colliders here.
class World
{
public:
    World();

    void Update(float dt);
    void Render(const CameraRig& cameraRig, float aspect, float time);

    void ToggleColliderDebug();
    bool ColliderDebugVisible() const { return colliderDebugVisible_; }
    void ToggleSkybox() { skyboxEnabled_ = !skyboxEnabled_; }
    bool SkyboxEnabled() const { return skyboxEnabled_; }
    void ToggleMap() { mapOverlay_.Toggle(); }
    bool MapVisible() const { return mapOverlay_.Visible(); }
    void AddObject(std::unique_ptr<SceneObject> object, bool transparent = false, bool collider = false);

    Terrain& GetTerrain() { return terrain_; }
    LightSystem& GetLights() { return lights_; }
    CollisionWorld& GetCollisions() { return collisions_; }
    TextureManager& GetTextures() { return textures_; }
    PatrolVehicle& GetVehicle() { return vehicle_; }
    ZoneId CurrentZone(const glm::vec3& position) const { return ZoneAt(position); }

private:
    void BuildDecorations();
    void BuildZoneBeacons();

    TextureManager textures_;
    Terrain terrain_;
    WaterAtmosphere atmosphere_;
    LightSystem lights_;
    CollisionWorld collisions_;
    PatrolVehicle vehicle_;
    Renderer renderer_;
    MapOverlay mapOverlay_;

    std::vector<std::unique_ptr<SceneObject>> opaqueObjects_;
    std::vector<std::unique_ptr<SceneObject>> transparentObjects_;
    std::vector<SceneObject*> animatedObjects_;
    std::unique_ptr<SceneObject> colliderDebug_;
    bool colliderDebugVisible_ = false;
    bool skyboxEnabled_ = true;
};
} // namespace bb
