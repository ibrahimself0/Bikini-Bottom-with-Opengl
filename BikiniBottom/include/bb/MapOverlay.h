#pragma once

#include <bb/Texture.h>

#include <glm/glm.hpp>
#include <oph/Mesh.h>
#include <oph/Shader.h>

namespace bb
{
// Top-down sector map HUD: shows the five city zones, the viewer's position and
// heading, and pulses the ring of the sector currently occupied.
class MapOverlay
{
public:
    MapOverlay();

    void Render(const Texture& mapTexture, const glm::vec3& cameraPosition,
                const glm::vec3& forward, float aspect, float time);

    bool Visible() const { return visible_; }
    void Toggle() { visible_ = !visible_; }

private:
    oph::Shader shader_;
    oph::Mesh quad_;
    bool visible_ = true;
};
} // namespace bb
