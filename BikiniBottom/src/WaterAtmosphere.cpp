#include <bb/WaterAtmosphere.h>
#include <bb/Config.h>
#include <bb/MathUtils.h>

#include <cmath>

namespace bb
{
namespace
{
constexpr int kBubbleCount = 80;
} // namespace

WaterAtmosphere::WaterAtmosphere()
{
    backdrop_ = std::make_unique<SceneObject>(BuildBackdrop(), Material{}, glm::vec3(0.0f), "Water Backdrop");
    surface_ = std::make_unique<SceneObject>(BuildSurface(), materials::Glass(), glm::vec3(0.0f), "Ocean Surface");
    surface_->material.alpha = 0.30f;
    surface_->material.reflectivity = 0.85f;
    surface_->material.shininess = 128.0f;
    surface_->material.color = { 0.48f, 0.88f, 0.96f };

    shafts_ = std::make_unique<SceneObject>(BuildShafts(), Material{}, glm::vec3(0.0f), "Light Shafts");
    shafts_->material = { { 0.55f, 0.92f, 1.00f }, "", 0.085f, 16.0f, 0.25f,
                          { 0.06f, 0.16f, 0.19f }, true, false };

    bubbleTemplate_ = BuildBubbleTemplate();
    bubbles_ = std::make_unique<SceneObject>(bubbleTemplate_, materials::Bubble(), glm::vec3(0.0f), "Bubbles");
    bubbleState_.reserve(kBubbleCount);
    for (int i = 0; i < kBubbleCount; ++i)
    {
        const float x = (math::Hash2(i, 3, 11) * 2.0f - 1.0f) * (kWorldHalfSize - 12.0f);
        const float z = (math::Hash2(i, 7, 19) * 2.0f - 1.0f) * (kWorldHalfSize - 12.0f);
        const float y = math::Hash2(i, 11, 29) * (kWaterSurfaceY - 4.0f);
        bubbleState_.push_back({ { x, y, z },
                                 1.4f + 2.4f * math::Hash2(i, 13, 37),
                                 6.2831853f * math::Hash2(i, 17, 43),
                                 0.25f + 1.1f * math::Hash2(i, 23, 53) });
    }
}

geometry::MeshData WaterAtmosphere::BuildBackdrop() const
{
    geometry::MeshData mesh;
    // Clip-space fullscreen quad; the backdrop vertex shader ignores uView/uProjection.
    geometry::AppendFace(mesh, { -1.0f, -1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f },
                         { 1.0f, 1.0f, 0.0f }, { -1.0f, 1.0f, 0.0f },
                         { 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f });
    return mesh;
}

geometry::MeshData WaterAtmosphere::BuildSurface() const
{
    geometry::MeshData mesh = geometry::MakePlane(kWorldHalfSize, 64, { 1.0f, 1.0f, 1.0f }, 12.0f);
    for (oph::Vertex& vertex : mesh.vertices)
    {
        vertex.position.y = kWaterSurfaceY;
    }
    return mesh;
}

geometry::MeshData WaterAtmosphere::BuildShafts() const
{
    geometry::MeshData mesh;
    for (int i = 0; i < 9; ++i)
    {
        const float angle = 6.2831853f * static_cast<float>(i) / 9.0f;
        const float dist = 18.0f + 55.0f * math::Hash2(i, 5, 61);
        const glm::vec3 center{ std::cos(angle) * dist, kWaterSurfaceY - 23.0f, std::sin(angle) * dist };
        geometry::AppendCylinder(mesh, center, 6.5f + 3.0f * math::Hash2(i, 9, 67),
                                 1.8f, 46.0f, 12, { 1.0f, 1.0f, 1.0f }, false, false);
    }
    return mesh;
}

geometry::MeshData WaterAtmosphere::BuildBubbleTemplate()
{
    geometry::MeshData mesh;
    geometry::AppendSphere(mesh, { 0.0f, 0.0f, 0.0f }, 1.0f, 5, 7, { 1.0f, 1.0f, 1.0f });
    const std::size_t perBubble = mesh.vertices.size();
    const std::size_t indexPerBubble = mesh.indices.size();
    mesh.vertices.reserve(perBubble * kBubbleCount);
    mesh.indices.reserve(indexPerBubble * kBubbleCount);

    for (int i = 1; i < kBubbleCount; ++i)
    {
        const auto baseVertex = static_cast<GLuint>(mesh.vertices.size());
        const auto baseIndex = mesh.indices.size();
        for (std::size_t v = 0; v < perBubble; ++v)
        {
            mesh.vertices.push_back(mesh.vertices[v]);
        }
        for (std::size_t idx = 0; idx < indexPerBubble; ++idx)
        {
            mesh.indices.push_back(mesh.indices[idx] + baseVertex);
        }
        (void)baseIndex;
    }
    return mesh;
}

void WaterAtmosphere::Update(float dt, const glm::vec3& /*cameraPosition*/)
{
    elapsed_ += dt;
    const std::size_t perBubble = bubbleTemplate_.vertices.size() / kBubbleCount;
    if (perBubble == 0)
    {
        return;
    }

    std::vector<oph::Vertex> updated = bubbleTemplate_.vertices;
    for (int i = 0; i < kBubbleCount; ++i)
    {
        const Bubble& bubble = bubbleState_[static_cast<std::size_t>(i)];
        const float travel = std::fmod(bubble.origin.y + elapsed_ * bubble.speed, kWaterSurfaceY - 2.0f);
        const float scale = 0.12f + 0.24f * math::Hash2(i, 29, 71);
        const glm::vec3 center{ bubble.origin.x + std::sin(elapsed_ * 0.8f + bubble.phase) * bubble.sway,
                                travel,
                                bubble.origin.z + std::cos(elapsed_ * 0.7f + bubble.phase) * bubble.sway };
        for (std::size_t v = 0; v < perBubble; ++v)
        {
            oph::Vertex& vertex = updated[static_cast<std::size_t>(i) * perBubble + v];
            // template vertex is a unit sphere centered at origin
            vertex.position = center + bubbleTemplate_.vertices[v].position * scale;
        }
    }
    bubbles_->Mesh().UpdateVertices(updated);
}
} // namespace bb
