#include <bb/MapOverlay.h>
#include <bb/Config.h>

#include <cmath>
#include <string>

namespace bb
{
MapOverlay::MapOverlay()
    : shader_("shaders/map.vert", "shaders/map.frag")
{
    // Full [0,1] quad; the vertex shader places it in screen space.
    const glm::vec3 c{ 1.0f };
    const std::vector<oph::Vertex> vertices{
        { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f }, c },
        { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f }, c },
        { { 1.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f }, c },
        { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f }, c }
    };
    quad_ = oph::Mesh(vertices, { 0, 1, 2, 0, 2, 3 });
}

void MapOverlay::Render(const Texture& mapTexture, const glm::vec3& cameraPosition,
                        const glm::vec3& forward, float aspect, float time)
{
    if (!visible_)
    {
        return;
    }

    const float invSpan = 1.0f / (2.0f * kWorldHalfSize);
    const glm::vec2 playerUV{
        (cameraPosition.x + kWorldHalfSize) * invSpan,
        (cameraPosition.z + kWorldHalfSize) * invSpan
    };
    const float heading = std::atan2(forward.x, -forward.z);

    const ZoneId zone = ZoneAt(cameraPosition);
    int activeSector = -1;
    for (std::size_t i = 0; i < Zones().size(); ++i)
    {
        if (Zones()[i].id == zone)
        {
            activeSector = static_cast<int>(i);
            break;
        }
    }

    glm::vec2 centers[5];
    float radii[5];
    for (std::size_t i = 0; i < Zones().size(); ++i)
    {
        const ZoneInfo& z = Zones()[i];
        centers[i] = glm::vec2{
            (z.center.x + kWorldHalfSize) * invSpan,
            (z.center.y + kWorldHalfSize) * invSpan
        };
        radii[i] = z.radius * invSpan;
    }

    shader_.Activate();
    shader_.SetFloat("uAspect", aspect);
    shader_.SetVec2("uPlayerUV", playerUV);
    shader_.SetFloat("uHeading", heading);
    shader_.SetInt("uActiveSector", activeSector);
    shader_.SetFloat("uTime", time);
    for (int i = 0; i < 5; ++i)
    {
        shader_.SetVec2(("uSectorCenters[" + std::to_string(i) + "]").c_str(), centers[i]);
        shader_.SetFloat(("uSectorRadii[" + std::to_string(i) + "]").c_str(), radii[i]);
    }
    mapTexture.Bind(0);
    shader_.SetInt("uMap", 0);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    quad_.Draw();
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}
} // namespace bb
