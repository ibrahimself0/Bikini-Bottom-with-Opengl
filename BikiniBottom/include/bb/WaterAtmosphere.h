#pragma once

#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
// Underwater atmosphere: depth-gradient backdrop, animated ocean surface,
// descending light shafts and rising bubble particles (dynamic oph::Mesh).
class WaterAtmosphere
{
public:
    WaterAtmosphere();

    void Update(float dt, const glm::vec3& cameraPosition);

    const SceneObject& Backdrop() const { return *backdrop_; }
    const SceneObject& Surface() const { return *surface_; }
    const SceneObject& LightShafts() const { return *shafts_; }
    const SceneObject& Bubbles() const { return *bubbles_; }

private:
    struct Bubble
    {
        glm::vec3 origin{ 0.0f };
        float speed = 2.0f;
        float phase = 0.0f;
        float sway = 0.6f;
    };

    geometry::MeshData BuildBackdrop() const;
    geometry::MeshData BuildSurface() const;
    geometry::MeshData BuildShafts() const;
    geometry::MeshData BuildBubbleTemplate();

    std::unique_ptr<SceneObject> backdrop_;
    std::unique_ptr<SceneObject> surface_;
    std::unique_ptr<SceneObject> shafts_;
    std::unique_ptr<SceneObject> bubbles_;

    std::vector<Bubble> bubbleState_;
    geometry::MeshData bubbleTemplate_;
    float elapsed_ = 0.0f;
};
} // namespace bb
