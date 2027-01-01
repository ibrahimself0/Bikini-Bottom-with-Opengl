#pragma once

#include <bb/CollisionWorld.h>
#include <bb/LightSystem.h>
#include <bb/Renderer.h>
#include <bb/Roads.h>
#include <bb/SceneObject.h>
#include <bb/Terrain.h>
#include <bb/TextureManager.h>
#include <bb/WaterAtmosphere.h>
#include <bb/Zone2KrustyKrab.h>

#include <memory>
#include <vector>

namespace bb
{
class CameraRig;

// Owns every static/animated object in the foundation world and coordinates
// per-frame updates and rendering. Zone 2 is built here; the remaining zones
// have placeholder files ready to be filled in and registered the same way.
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
    void AddObject(std::unique_ptr<SceneObject> object, bool transparent = false, bool collider = false);

    Terrain& GetTerrain() { return terrain_; }
    LightSystem& GetLights() { return lights_; }
    CollisionWorld& GetCollisions() { return collisions_; }
    TextureManager& GetTextures() { return textures_; }
    ZoneId CurrentZone(const glm::vec3& position) const { return ZoneAt(position); }

private:
    TextureManager textures_;
    Terrain terrain_;
    WaterAtmosphere atmosphere_;
    LightSystem lights_;
    CollisionWorld collisions_;
    Roads roads_;
    Zone2KrustyKrab zone2_;
    Renderer renderer_;

    std::vector<std::unique_ptr<SceneObject>> opaqueObjects_;
    std::vector<std::unique_ptr<SceneObject>> transparentObjects_;
    std::unique_ptr<SceneObject> colliderDebug_;
    bool colliderDebugVisible_ = false;
    bool skyboxEnabled_ = true;
};
} // namespace bb
