#include <bb/ZoneSigns.h>
#include <bb/Geometry.h>
#include <bb/Material.h>

#include <cmath>

namespace bb
{
namespace
{
constexpr float kBoardWidth  = 14.0f;
constexpr float kBoardHeight = 5.25f; // 8:3 to match the 1024x384 sign textures
constexpr float kBoardCenterY = 4.75f;
constexpr float kPostHeight   = 7.6f;
constexpr float kPostOffset   = 5.0f;

struct SignPlacement
{
    const char* texture;
    glm::vec2 position; // XZ center of the sign
    glm::vec2 front;    // XZ direction the text faces
};

// Verified against every road corridor and apron so no board or post overlaps
// the pavement, curbs or sand edges, while still facing the nearby road.
const SignPlacement kSigns[] = {
    { "sign_zone1", { -64.6f,  35.0f }, { 0.800f, 0.600f } }, // Zone 1, north of the main road
    { "sign_pad",   { -12.0f,-110.0f }, { 0.800f, 0.600f } }, // Rocket Pad, west of the north spur
    { "sign_zone2", { -82.0f,  96.0f }, { 0.900f, 0.300f } }, // Zone 2, beside the side street
    { "sign_zone3", {  72.0f, -34.0f }, { 0.100f, 0.995f } }, // Zone 3 entrance, north of the park path
    { "sign_zone4", {  54.0f,  90.0f }, { 0.600f, 0.800f } }  // Zone 4, approaching the harbor plaza
};

void AppendOrientedBox(geometry::MeshData& mesh, const glm::vec3& center,
                       const glm::vec3& right, const glm::vec3& front,
                       const glm::vec3& half, const glm::vec3& color)
{
    const glm::vec3 up = glm::cross(front, right);
    const glm::vec3 r = right * half.x;
    const glm::vec3 u = up * half.y;
    const glm::vec3 f = front * half.z;
    const glm::vec2 uv{ 0.25f, 0.25f };

    // front (+front)
    geometry::AppendFace(mesh, center - r - u + f, center + r - u + f,
                         center + r + u + f, center - r + u + f, front, color, uv);
    // back (-front)
    geometry::AppendFace(mesh, center + r - u - f, center - r - u - f,
                         center - r + u - f, center + r + u - f, -front, color, uv);
    // right (+right)
    geometry::AppendFace(mesh, center + r - u + f, center + r - u - f,
                         center + r + u - f, center + r + u + f, right, color, uv);
    // left (-right)
    geometry::AppendFace(mesh, center - r - u - f, center - r - u + f,
                         center - r + u + f, center - r + u - f, -right, color, uv);
    // top (+up)
    geometry::AppendFace(mesh, center - r + u + f, center + r + u + f,
                         center + r + u - f, center - r + u - f, up, color, uv);
    // bottom (-up)
    geometry::AppendFace(mesh, center - r - u - f, center + r - u - f,
                         center + r - u + f, center - r - u + f, -up, color, uv);
}
} // namespace

ZoneSigns::ZoneSigns()
{
    geometry::MeshData frames;
    const glm::vec3 wood{ 0.96f, 0.86f, 0.72f };
    const glm::vec3 darkWood{ 0.62f, 0.56f, 0.48f };

    for (const SignPlacement& sign : kSigns)
    {
        const glm::vec3 front = glm::normalize(glm::vec3(sign.front.x, 0.0f, sign.front.y));
        const glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front));
        const glm::vec3 center{ sign.position.x, kBoardCenterY, sign.position.y };

        // Textured wooden plank face with UV (0,0) bottom-left -> (1,1) top-right.
        const glm::vec3 halfRight = right * (kBoardWidth * 0.5f);
        const glm::vec3 halfUp{ 0.0f, kBoardHeight * 0.5f, 0.0f };
        const glm::vec3 faceCenter = center + front * 0.14f;
        geometry::MeshData board;
        const std::uint32_t base = static_cast<std::uint32_t>(board.vertices.size());
        board.vertices.push_back(oph::Vertex{ faceCenter - halfRight - halfUp, front, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } });
        board.vertices.push_back(oph::Vertex{ faceCenter + halfRight - halfUp, front, { 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } });
        board.vertices.push_back(oph::Vertex{ faceCenter + halfRight + halfUp, front, { 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } });
        board.vertices.push_back(oph::Vertex{ faceCenter - halfRight + halfUp, front, { 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } });
        board.indices.insert(board.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });

        Material material = materials::Flat(glm::vec3(1.0f), 12.0f, 0.0f);
        material.texture = sign.texture;
        material.receivesCaustics = false;
        // Vertical boards receive grazing sunlight; a soft warm self-lit lift
        // keeps the four requirement lines readable without washing out the wood.
        material.emissive = { 0.17f, 0.15f, 0.11f };
        boards_.push_back(std::make_unique<SceneObject>(std::move(board), material,
                                                        glm::vec3(0.0f), "Zone Sign"));

        // Wooden backing, two rounded wooden posts planted at ground level and
        // a lower cross-brace so the stand reads as a single rustic structure.
        AppendOrientedBox(frames, center, right, front,
                          { kBoardWidth * 0.5f + 0.15f, kBoardHeight * 0.5f + 0.15f, 0.12f },
                          darkWood);
        for (int side = -1; side <= 1; side += 2)
        {
            const glm::vec3 postCenter = center + right * (side * kPostOffset)
                                       - glm::vec3(0.0f, kBoardCenterY - kPostHeight * 0.5f, 0.0f);
            geometry::AppendCylinder(frames, postCenter, 0.30f, 0.28f, kPostHeight, 10, wood, true, false);
        }
        const glm::vec3 braceCenter{ sign.position.x, 1.35f, sign.position.y };
        AppendOrientedBox(frames, braceCenter, right, front,
                          { kPostOffset + 0.28f, 0.16f, 0.16f }, darkWood);
    }

    Material frameMaterial = materials::Wood();
    frameMaterial.shininess = 16.0f;
    frames_ = std::make_unique<SceneObject>(std::move(frames), frameMaterial,
                                            glm::vec3(0.0f), "Zone Sign Wooden Stands");
}
} // namespace bb
