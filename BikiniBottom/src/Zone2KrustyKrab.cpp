#include <bb/Zone2KrustyKrab.h>
#include <bb/CollisionWorld.h>
#include <bb/Geometry.h>
#include <bb/LightSystem.h>
#include <bb/Material.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bb
{
namespace
{
constexpr float kPi = 3.14159265359f;

// Axis-aligned box in an arbitrary right-handed basis (right x up = front).
void AppendBasisBox(geometry::MeshData& mesh, const glm::vec3& center,
                    const glm::vec3& right, const glm::vec3& up, const glm::vec3& front,
                    const glm::vec3& half, const glm::vec3& color, float uvTile = 2.0f)
{
    const glm::vec3 r = right * half.x;
    const glm::vec3 u = up * half.y;
    const glm::vec3 f = front * half.z;
    const glm::vec2 uv{ 1.0f / uvTile, 1.0f / uvTile };

    geometry::AppendFace(mesh, center - r - u + f, center + r - u + f,
                         center + r + u + f, center - r + u + f, front, color, uv);
    geometry::AppendFace(mesh, center + r - u - f, center - r - u - f,
                         center - r + u - f, center + r + u - f, -front, color, uv);
    geometry::AppendFace(mesh, center + r - u + f, center + r - u - f,
                         center + r + u - f, center + r + u + f, right, color, uv);
    geometry::AppendFace(mesh, center - r - u - f, center - r - u + f,
                         center - r + u + f, center - r + u - f, -right, color, uv);
    geometry::AppendFace(mesh, center - r + u + f, center + r + u + f,
                         center + r + u - f, center - r + u - f, up, color, uv);
    geometry::AppendFace(mesh, center - r - u - f, center + r - u - f,
                         center + r - u + f, center - r - u + f, -up, color, uv);
}

// Rectangular beam connecting two 3D points.
void AppendBeam(geometry::MeshData& mesh, const glm::vec3& a, const glm::vec3& b,
                float thickness, const glm::vec3& color)
{
    const glm::vec3 delta = b - a;
    const float length = glm::length(delta);
    if (length < 1.0e-4f)
    {
        return;
    }
    const glm::vec3 front = delta / length;
    glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front);
    if (glm::length(right) < 0.01f)
    {
        right = glm::vec3(1.0f, 0.0f, 0.0f);
    }
    right = glm::normalize(right);
    const glm::vec3 up = glm::normalize(glm::cross(front, right));
    AppendBasisBox(mesh, (a + b) * 0.5f, right, up, front,
                   { thickness * 0.5f, thickness * 0.5f, length * 0.5f }, color, 1.0f);
}

// Semi-elliptical barrel roof running along X (the Krusty Krab lobster-trap top).
void AppendArchRoof(geometry::MeshData& mesh, float x0, float x1, float cz,
                    float yBase, float rz, float ry, int segments, const glm::vec3& color)
{
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = kPi * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = kPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        const float am = (a0 + a1) * 0.5f;
        const glm::vec3 p0{ x0, yBase + ry * std::sin(a0), cz + rz * std::cos(a0) };
        const glm::vec3 p1{ x1, yBase + ry * std::sin(a0), cz + rz * std::cos(a0) };
        const glm::vec3 p2{ x1, yBase + ry * std::sin(a1), cz + rz * std::cos(a1) };
        const glm::vec3 p3{ x0, yBase + ry * std::sin(a1), cz + rz * std::cos(a1) };
        const glm::vec3 normal = glm::normalize(glm::vec3(0.0f, std::sin(am) / ry, std::cos(am) / rz));
        geometry::AppendFace(mesh, p0, p1, p2, p3, normal, color, { 0.5f, 0.5f });
    }
}

void AppendArchCap(geometry::MeshData& mesh, float x, float cz, float yBase,
                   float rz, float ry, int segments, const glm::vec3& color, bool east)
{
    const glm::vec3 normal{ east ? 1.0f : -1.0f, 0.0f, 0.0f };
    const glm::vec3 center{ x, yBase, cz };
    const auto addTri = [&](const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
    {
        const auto base = static_cast<GLuint>(mesh.vertices.size());
        mesh.vertices.push_back(oph::Vertex{ a, normal, { 0.5f, 0.5f }, color });
        mesh.vertices.push_back(oph::Vertex{ b, normal, { 0.5f, 0.5f }, color });
        mesh.vertices.push_back(oph::Vertex{ c, normal, { 0.5f, 0.5f }, color });
        mesh.indices.insert(mesh.indices.end(), { base, base + 1, base + 2 });
    };
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = kPi * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = kPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec3 p0{ x, yBase + ry * std::sin(a0), cz + rz * std::cos(a0) };
        const glm::vec3 p1{ x, yBase + ry * std::sin(a1), cz + rz * std::cos(a1) };
        if (east)
        {
            addTri(center, p1, p0);
        }
        else
        {
            addTri(center, p0, p1);
        }
    }
}

// Wooden roof/body nameplate with a plank frame and supporting brackets.
void AppendNameplate(geometry::MeshData& board, geometry::MeshData& frame,
                     const glm::vec3& center, const glm::vec3& front,
                     float width, float height, const glm::vec3& frameColor,
                     const std::vector<glm::vec3>& supports)
{
    const glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), front));
    const glm::vec3 up{ 0.0f, 1.0f, 0.0f };
    const glm::vec3 halfRight = right * (width * 0.5f);
    const glm::vec3 halfUp = up * (height * 0.5f);
    const glm::vec3 face = center + front * 0.12f;

    const auto base = static_cast<GLuint>(board.vertices.size());
    board.vertices.push_back(oph::Vertex{ face - halfRight - halfUp, front, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } });
    board.vertices.push_back(oph::Vertex{ face + halfRight - halfUp, front, { 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } });
    board.vertices.push_back(oph::Vertex{ face + halfRight + halfUp, front, { 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } });
    board.vertices.push_back(oph::Vertex{ face - halfRight + halfUp, front, { 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } });
    board.indices.insert(board.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });

    AppendBasisBox(frame, center, right, up, front,
                   { width * 0.5f + 0.18f, height * 0.5f + 0.18f, 0.11f },
                   frameColor, 1.0f);
    for (const glm::vec3& end : supports)
    {
        AppendBeam(frame, center - front * 0.08f, end, 0.32f, frameColor);
    }
}

void AddCollider(CollisionWorld& collisions, const glm::vec3& center,
                 const glm::vec3& halfExtents, const char* tag)
{
    Collider c;
    c.shape = ColliderShape::AABB;
    c.center = center;
    c.halfExtents = halfExtents;
    c.radius = glm::max(halfExtents.x, halfExtents.z);
    c.tag = tag;
    collisions.Add(c);
}

// The Krusty Krab: a warm red-brown lobster-trap restaurant on the west side
// of the side street, with a curved barrel roof, ribbed trim, lit windows and
// a crab emblem above its nameplate.
void BuildKrustyKrab(geometry::MeshData& wood, geometry::MeshData& metal,
                     geometry::MeshData& flat, geometry::MeshData& glass,
                     geometry::MeshData& glowWarm, geometry::MeshData& board,
                     geometry::MeshData& frame)
{
    const glm::vec3 warmWood{ 1.10f, 0.80f, 0.74f };
    const glm::vec3 darkWood{ 0.60f, 0.46f, 0.40f };
    const glm::vec3 brass{ 1.00f, 0.82f, 0.42f };
    const glm::vec3 cream{ 0.96f, 0.88f, 0.70f };
    const glm::vec3 crabRed{ 0.96f, 0.26f, 0.16f };

    // Grounded plinth, main walls and curved barrel roof.
    geometry::AppendBox(wood, { -140.0f, 0.0f, 82.0f }, { -108.0f, 1.2f, 106.0f }, darkWood, 2.0f);
    geometry::AppendBox(wood, { -139.2f, 1.2f, 83.0f }, { -108.8f, 10.2f, 105.0f }, warmWood, 2.0f);
    AppendArchRoof(wood, -140.0f, -108.0f, 94.0f, 10.2f, 11.0f, 5.8f, 20, warmWood);
    AppendArchCap(wood, -140.0f, 94.0f, 10.2f, 11.0f, 5.8f, 20, warmWood, false);
    AppendArchCap(wood, -108.0f, 94.0f, 10.2f, 11.0f, 5.8f, 20, warmWood, true);

    // Horizontal plank bands and curved lobster-trap ribs.
    for (float y : { 3.6f, 7.0f, 10.1f })
    {
        geometry::AppendBox(wood, { -139.5f, y - 0.14f, 82.8f }, { -108.4f, y + 0.14f, 83.15f }, darkWood, 1.0f);
        geometry::AppendBox(wood, { -139.5f, y - 0.14f, 104.85f }, { -108.4f, y + 0.14f, 105.2f }, darkWood, 1.0f);
        geometry::AppendBox(wood, { -139.5f, y - 0.14f, 82.8f }, { -139.15f, y + 0.14f, 105.2f }, darkWood, 1.0f);
    }
    for (float x : { -138.5f, -128.0f, -117.5f, -108.3f })
    {
        const int segments = 16;
        for (int i = 0; i < segments; ++i)
        {
            const float a0 = kPi * static_cast<float>(i) / static_cast<float>(segments);
            const float a1 = kPi * static_cast<float>(i + 1) / static_cast<float>(segments);
            const glm::vec3 p0{ x, 10.2f + 5.8f * std::sin(a0), 94.0f + 11.0f * std::cos(a0) };
            const glm::vec3 p1{ x, 10.2f + 5.8f * std::sin(a1), 94.0f + 11.0f * std::cos(a1) };
            AppendBeam(wood, p0, p1, 0.34f, darkWood);
        }
    }

    // Front (east) entrance facing the side street.
    geometry::AppendBox(wood, { -108.7f, 0.25f, 90.6f }, { -107.6f, 5.6f, 97.4f }, darkWood, 1.0f);
    geometry::AppendBox(wood, { -107.9f, 0.30f, 91.2f }, { -107.3f, 5.2f, 96.8f }, warmWood, 1.0f);
    geometry::AppendSphere(metal, { -107.1f, 2.7f, 96.0f }, 0.18f, 8, 12, brass);
    for (float z : { 89.2f, 98.8f })
    {
        geometry::AppendBox(metal, { -108.0f, 4.9f, z - 0.12f }, { -106.4f, 5.12f, z + 0.12f }, brass, 1.0f);
        geometry::AppendBox(glowWarm, { -106.5f, 4.2f, z - 0.42f }, { -105.7f, 5.1f, z + 0.42f }, glm::vec3(1.0f));
    }

    // Glossy blue windows with wooden frames and cross mullions.
    const glm::vec3 frameRight{ 0.0f, 0.0f, -1.0f };
    const glm::vec3 frameFront{ 1.0f, 0.0f, 0.0f };
    const glm::vec3 frameUp{ 0.0f, 1.0f, 0.0f };
    for (float z : { 86.3f, 101.7f })
    {
        AppendBasisBox(frame, { -108.68f, 5.4f, z }, frameRight, frameUp, frameFront,
                       { 2.15f, 2.35f, 0.25f }, darkWood, 1.0f);
        AppendBasisBox(glass, { -108.40f, 5.4f, z }, frameRight, frameUp, frameFront,
                       { 1.85f, 2.05f, 0.06f }, glm::vec3(1.0f));
        AppendBasisBox(frame, { -108.32f, 5.4f, z }, frameRight, frameUp, frameFront,
                       { 0.09f, 2.05f, 0.08f }, darkWood, 1.0f);
        AppendBasisBox(frame, { -108.32f, 5.4f, z }, frameRight, frameUp, frameFront,
                       { 1.85f, 0.09f, 0.08f }, darkWood, 1.0f);
    }
    for (float x : { -130.0f, -118.0f })
    {
        geometry::AppendBox(frame, { x - 2.0f, 3.2f, 104.9f }, { x + 2.0f, 7.5f, 105.25f }, darkWood, 1.0f);
        geometry::AppendBox(glass, { x - 1.7f, 3.5f, 105.0f }, { x + 1.7f, 7.2f, 105.3f }, glm::vec3(1.0f));
        geometry::AppendBox(frame, { x - 0.08f, 3.5f, 105.25f }, { x + 0.08f, 7.2f, 105.42f }, darkWood, 1.0f);
    }

    // Raised wooden entrance porch with posts and a small canopy.
    geometry::AppendBox(wood, { -108.0f, 0.0f, 88.0f }, { -103.5f, 0.36f, 100.0f }, darkWood, 1.0f);
    for (float z : { 88.4f, 99.6f })
    {
        geometry::AppendCylinder(wood, { -103.9f, 3.5f, z }, 0.22f, 0.20f, 6.6f, 8, darkWood, true, false);
    }
    AppendBeam(wood, { -108.0f, 7.6f, 88.0f }, { -103.2f, 6.6f, 88.0f }, 0.35f, darkWood);
    AppendBeam(wood, { -108.0f, 7.6f, 100.0f }, { -103.2f, 6.6f, 100.0f }, 0.35f, darkWood);
    geometry::AppendBox(wood, { -108.0f, 6.7f, 88.0f }, { -103.2f, 7.15f, 100.0f }, warmWood, 1.0f);

    // Nameplate mounted on the east gable, supported by posts planted on the roof.
    AppendNameplate(board, frame, { -107.9f, 14.9f, 94.0f }, frameFront,
                    14.0f, 3.5f, darkWood,
                    { { -112.0f, 15.3f, 89.0f }, { -112.0f, 15.3f, 99.0f } });

    // Simple stylized crab emblem perched above the nameplate on a roof strut.
    AppendBeam(frame, { -108.8f, 15.8f, 94.0f }, { -108.8f, 19.2f, 94.0f }, 0.30f, darkWood);
    geometry::AppendEllipsoid(flat, { -108.5f, 19.6f, 94.0f }, { 0.45f, 0.95f, 1.55f }, 8, 12, crabRed);
    for (int side = -1; side <= 1; side += 2)
    {
        geometry::AppendEllipsoid(flat, { -108.5f, 20.5f, 94.0f + side * 1.8f },
                                  { 0.35f, 0.60f, 0.85f }, 8, 10, crabRed);
        geometry::AppendCylinder(frame, { -108.5f, 20.6f, 94.0f + side * 0.55f },
                                 0.09f, 0.09f, 0.85f, 6, cream, true, true);
        geometry::AppendSphere(flat, { -108.5f, 21.1f, 94.0f + side * 0.55f }, 0.22f, 6, 8, cream);
    }

    // Barrels and crates beside the porch.
    for (float z : { 85.0f, 103.0f })
    {
        geometry::AppendCylinder(wood, { -105.4f, 1.35f, z }, 0.95f, 0.85f, 2.7f, 10, warmWood, true, true);
        geometry::AppendTorus(metal, { -105.4f, 2.1f, z }, 0.96f, 0.07f, 12, 6, brass);
    }
}

// The Chum Bucket: a dull greenish steel tapered bucket across the side street,
// complete with riveted ribs, bucket-handle arch, nameplate and glowing chum vat.
void BuildChumBucket(geometry::MeshData& metal, geometry::MeshData& glowGreen,
                     geometry::MeshData& board, geometry::MeshData& frame)
{
    const glm::vec3 bucketSteel{ 0.82f, 1.00f, 0.72f };
    const glm::vec3 darkSteel{ 0.52f, 0.64f, 0.48f };
    const glm::vec3 rustySteel{ 0.90f, 0.72f, 0.52f };
    const glm::vec3 darkWood{ 0.60f, 0.46f, 0.40f };
    const glm::vec3 westFront{ -1.0f, 0.0f, 0.0f };
    const glm::vec3 right{ 0.0f, 0.0f, 1.0f };
    const glm::vec3 up{ 0.0f, 1.0f, 0.0f };

    // Grounded plinth and tapered bucket body.
    geometry::AppendCylinder(metal, { -62.0f, 0.6f, 96.0f }, 8.6f, 8.6f, 1.2f, 24, darkSteel, true, true);
    geometry::AppendCylinder(metal, { -62.0f, 8.2f, 96.0f }, 8.0f, 11.5f, 14.0f, 24, bucketSteel, true, true);
    geometry::AppendTorus(metal, { -62.0f, 15.2f, 96.0f }, 11.5f, 0.62f, 32, 8, darkSteel);
    geometry::AppendTorus(metal, { -62.0f, 1.5f, 96.0f }, 8.1f, 0.42f, 24, 8, darkSteel);

    // Vertical reinforcing ribs and rivet bands.
    for (int i = 0; i < 12; ++i)
    {
        const float a = kPi * 2.0f * static_cast<float>(i) / 12.0f;
        const glm::vec3 bottom{ -62.0f + 8.0f * std::cos(a), 1.2f, 96.0f + 8.0f * std::sin(a) };
        const glm::vec3 top{ -62.0f + 11.5f * std::cos(a), 15.2f, 96.0f + 11.5f * std::sin(a) };
        AppendBeam(metal, bottom, top, 0.38f, darkSteel);
    }
    for (float y : { 5.5f, 10.0f })
    {
        const float t = (y - 1.2f) / 14.0f;
        const float r = 8.0f + 3.5f * t + 0.16f;
        geometry::AppendTorus(metal, { -62.0f, y, 96.0f }, r, 0.16f, 28, 6, rustySteel);
    }

    // Curved bucket-handle arch rising from two lugs on the rim.
    const int handleSegments = 14;
    for (int i = 0; i < handleSegments; ++i)
    {
        const float t0 = kPi * static_cast<float>(i) / static_cast<float>(handleSegments);
        const float t1 = kPi * static_cast<float>(i + 1) / static_cast<float>(handleSegments);
        const glm::vec3 p0{ -62.0f, 15.2f + 8.4f * std::sin(t0), 96.0f - 11.5f * std::cos(t0) };
        const glm::vec3 p1{ -62.0f, 15.2f + 8.4f * std::sin(t1), 96.0f - 11.5f * std::cos(t1) };
        AppendBeam(metal, p0, p1, 0.52f, darkSteel);
    }
    for (float z : { 84.5f, 107.5f })
    {
        geometry::AppendBox(metal, { -62.6f, 14.9f, z - 0.55f }, { -61.4f, 16.1f, z + 0.55f }, darkSteel, 1.0f);
    }

    // West-facing entrance door and small glowing chum portholes.
    AppendBasisBox(metal, { -70.6f, 2.9f, 96.0f }, right, up, westFront,
                   { 2.2f, 2.9f, 0.35f }, darkSteel, 1.0f);
    AppendBasisBox(metal, { -70.98f, 2.6f, 96.0f }, right, up, westFront,
                   { 1.7f, 2.5f, 0.10f }, rustySteel, 1.0f);
    AppendBasisBox(glowGreen, { -71.09f, 3.9f, 96.0f }, right, up, westFront,
                   { 0.90f, 0.30f, 0.06f }, glm::vec3(1.0f));
    for (float z : { 90.5f, 101.5f })
    {
        AppendBasisBox(metal, { -70.2f, 7.8f, z }, right, up, westFront,
                       { 1.05f, 1.05f, 0.45f }, darkSteel, 1.0f);
        AppendBasisBox(glowGreen, { -70.68f, 7.8f, z }, right, up, westFront,
                       { 0.75f, 0.75f, 0.06f }, glm::vec3(1.0f));
    }

    // Nameplate on two brackets anchored into the west side of the bucket.
    AppendNameplate(board, frame, { -73.4f, 11.8f, 96.0f }, westFront,
                    12.0f, 3.0f, darkWood,
                    { { -69.0f, 11.8f, 91.0f }, { -69.0f, 11.8f, 101.0f } });

    // Chum vat and connecting pipe beside the bucket (clear of the boardwalk sand).
    geometry::AppendCylinder(metal, { -68.0f, 2.25f, 110.0f }, 2.8f, 2.8f, 4.5f, 16, darkSteel, true, true);
    geometry::AppendTorus(metal, { -68.0f, 4.5f, 110.0f }, 2.8f, 0.25f, 18, 6, rustySteel);
    geometry::AppendCylinder(glowGreen, { -68.0f, 4.35f, 110.0f }, 2.45f, 2.45f, 0.25f, 16, glm::vec3(1.0f), true, true);
    AppendBeam(metal, { -65.0f, 7.8f, 104.0f }, { -67.4f, 4.6f, 108.5f }, 0.48f, rustySteel);
}

// Five colorful vendor stalls lining the south side of the boardwalk.
void BuildVendorStalls(geometry::MeshData& wood, geometry::MeshData& flat,
                       geometry::MeshData& glowWarm)
{
    const glm::vec3 darkWood{ 0.62f, 0.47f, 0.40f };
    const glm::vec3 counterWood{ 1.02f, 0.78f, 0.62f };
    const glm::vec3 cream{ 0.97f, 0.92f, 0.78f };
    const std::pair<float, glm::vec3> stalls[] = {
        { -80.0f, { 0.96f, 0.30f, 0.24f } },
        { -64.0f, { 0.24f, 0.78f, 0.82f } },
        { -48.0f, { 0.98f, 0.74f, 0.22f } },
        { -32.0f, { 0.96f, 0.42f, 0.62f } },
        { -16.0f, { 0.42f, 0.80f, 0.44f } }
    };
    const glm::vec3 goods[] = {
        { 0.96f, 0.42f, 0.20f }, { 0.42f, 0.84f, 0.36f }, { 0.98f, 0.76f, 0.24f }
    };

    for (std::size_t s = 0; s < std::size(stalls); ++s)
    {
        const float cx = stalls[s].first;
        const glm::vec3 accent = stalls[s].second;

        // Grounded deck, front counter and back shelf.
        geometry::AppendBox(wood, { cx - 6.0f, 0.0f, 133.0f }, { cx + 6.0f, 0.30f, 143.0f }, darkWood, 1.0f);
        geometry::AppendBox(wood, { cx - 5.2f, 0.30f, 133.5f }, { cx + 5.2f, 2.4f, 137.5f }, counterWood, 1.0f);
        geometry::AppendBox(flat, { cx - 5.2f, 1.35f, 133.38f }, { cx + 5.2f, 1.95f, 133.52f }, accent, 1.0f);
        geometry::AppendBox(wood, { cx - 5.2f, 3.4f, 141.0f }, { cx + 5.2f, 3.7f, 142.8f }, counterWood, 1.0f);

        // Four corner posts supporting the striped awning.
        for (float px : { cx - 5.4f, cx + 5.4f })
        {
            for (float pz : { 133.6f, 142.4f })
            {
                geometry::AppendCylinder(wood, { px, 3.45f, pz }, 0.22f, 0.20f, 6.3f, 8, darkWood, true, false);
            }
        }

        // Slanted striped awning (front high, back low) plus a striped valance.
        const int stripes = 6;
        const float stripeWidth = 12.0f / static_cast<float>(stripes);
        for (int i = 0; i < stripes; ++i)
        {
            const float x0 = cx - 6.0f + stripeWidth * static_cast<float>(i);
            const float x1 = x0 + stripeWidth;
            const glm::vec3 normal = glm::normalize(glm::vec3(0.0f, 10.4f, 1.4f));
            const glm::vec3 color = (i % 2 == 0) ? accent : cream;
            geometry::AppendFace(flat,
                                 { x0, 7.2f, 132.8f }, { x0, 5.8f, 143.2f },
                                 { x1, 5.8f, 143.2f }, { x1, 7.2f, 132.8f },
                                 normal, color, { 0.5f, 0.5f });
            geometry::AppendBox(flat, { x0, 6.55f, 132.70f }, { x1, 7.2f, 132.90f }, color, 1.0f);
        }

        // Produce bowls and a crate of goods on the counter.
        for (int i = 0; i < 3; ++i)
        {
            const float gx = cx - 3.2f + 3.2f * static_cast<float>(i);
            geometry::AppendBox(wood, { gx - 1.05f, 2.4f, 134.6f }, { gx + 1.05f, 2.85f, 136.6f }, darkWood, 1.0f);
            geometry::AppendSphere(flat, { gx, 3.05f, 135.6f }, 0.55f, 6, 10, goods[(s + static_cast<std::size_t>(i)) % 3]);
        }
        geometry::AppendBox(wood, { cx + 4.2f, 0.30f, 139.4f }, { cx + 5.5f, 2.0f, 141.4f }, darkWood, 1.0f);

        // Warm lamp under the front edge of the awning.
        geometry::AppendBox(glowWarm, { cx - 0.45f, 6.15f, 133.1f }, { cx + 0.45f, 6.65f, 133.6f }, glm::vec3(1.0f));
    }
}

Material BoardMaterial(const char* texture)
{
    Material m = materials::Flat(glm::vec3(1.0f), 12.0f, 0.0f);
    m.texture = texture;
    m.receivesCaustics = false;
    m.emissive = { 0.17f, 0.15f, 0.11f };
    return m;
}
} // namespace

Zone2KrustyKrab::Zone2KrustyKrab(LightSystem& lights, CollisionWorld& collisions)
{
    geometry::MeshData wood;
    geometry::MeshData metal;
    geometry::MeshData flat;
    geometry::MeshData glass;
    geometry::MeshData glowWarm;
    geometry::MeshData glowGreen;
    geometry::MeshData krustyBoard;
    geometry::MeshData chumBoard;
    geometry::MeshData frames;

    BuildKrustyKrab(wood, metal, flat, glass, glowWarm, krustyBoard, frames);
    BuildChumBucket(metal, glowGreen, chumBoard, frames);
    BuildVendorStalls(wood, flat, glowWarm);

    Material glassMaterial{ { 0.62f, 0.88f, 0.98f }, "", 1.0f, 96.0f, 0.55f,
                            { 0.02f, 0.06f, 0.09f }, false, false };
    Material awningMaterial = materials::Flat(glm::vec3(1.0f), 24.0f, 0.0f);
    awningMaterial.twoSided = true;

    objects_.push_back(std::make_unique<SceneObject>(std::move(wood), materials::Wood(),
                                                     glm::vec3(0.0f), "Zone 2 Wooden Structures"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(metal), materials::Metal(),
                                                     glm::vec3(0.0f), "Zone 2 Metal Structures"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(flat), awningMaterial,
                                                     glm::vec3(0.0f), "Zone 2 Awnings and Details"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(glass), glassMaterial,
                                                     glm::vec3(0.0f), "Zone 2 Windows"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(frames), materials::Wood(),
                                                     glm::vec3(0.0f), "Zone 2 Nameplate Frames"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(krustyBoard),
                                                     BoardMaterial("name_krusty_krab"),
                                                     glm::vec3(0.0f), "Krusty Krab Nameplate"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(chumBoard),
                                                     BoardMaterial("name_chum_bucket"),
                                                     glm::vec3(0.0f), "Chum Bucket Nameplate"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(glowWarm),
                                                     materials::Glow({ 1.0f, 0.80f, 0.42f }, 0.85f),
                                                     glm::vec3(0.0f), "Zone 2 Warm Lamps"));
    objects_.push_back(std::make_unique<SceneObject>(std::move(glowGreen),
                                                     materials::Glow({ 0.42f, 0.96f, 0.28f }, 0.65f),
                                                     glm::vec3(0.0f), "Zone 2 Chum Glow"));

    // Warm restaurant lamps, sickly chum glow and vendor stall lighting.
    lights.AddPointLight({ { -104.0f, 7.0f, 94.0f }, { 1.0f, 0.74f, 0.42f }, 34.0f, 1.0f, true });
    lights.AddPointLight({ { -74.0f, 8.0f, 96.0f }, { 0.52f, 1.0f, 0.42f }, 30.0f, 0.9f, true });
    lights.AddPointLight({ { -48.0f, 8.0f, 135.0f }, { 1.0f, 0.80f, 0.50f }, 48.0f, 0.9f, true });

    // Simple grounded collision volumes for the two restaurants, the chum vat
    // and each vendor stall (world-space meshes keep their object at the origin).
    AddCollider(collisions, { -124.0f, 8.0f, 94.0f }, { 16.0f, 8.0f, 12.0f }, "Krusty Krab");
    AddCollider(collisions, { -62.0f, 8.0f, 96.0f }, { 11.5f, 8.0f, 11.5f }, "Chum Bucket");
    AddCollider(collisions, { -68.0f, 2.25f, 110.0f }, { 2.8f, 2.25f, 2.8f }, "Chum Vat");
    for (float cx : { -80.0f, -64.0f, -48.0f, -32.0f, -16.0f })
    {
        AddCollider(collisions, { cx, 3.6f, 138.0f }, { 6.0f, 3.6f, 5.0f }, "Vendor Stall");
    }
}
} // namespace bb
