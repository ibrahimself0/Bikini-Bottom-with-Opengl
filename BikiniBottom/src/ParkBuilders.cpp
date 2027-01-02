#include <bb/ParkBuilders.h>

#include <cmath>

namespace bb
{
namespace
{
constexpr float kPi = 3.14159265359f;

struct Frame
{
    glm::vec3 a;
    glm::vec3 r;
    glm::vec3 u;
    glm::vec3 f;
    float s;
};

Frame MakeFrame(const ParkBasis& b)
{
    const float rad = glm::radians(b.yawDeg);
    const glm::vec3 f = glm::normalize(glm::vec3(std::sin(rad), 0.0f, std::cos(rad)));
    const glm::vec3 u{ 0.0f, 1.0f, 0.0f };
    const glm::vec3 r = glm::normalize(glm::cross(u, f));
    return { b.anchor, r, u, f, (b.scale > 0.0f) ? b.scale : 1.0f };
}

glm::vec3 P(const Frame& fr, float x, float y, float z)
{
    return fr.a + fr.r * (x * fr.s) + fr.u * (y * fr.s) + fr.f * (z * fr.s);
}

void Box(geometry::MeshData& m, const Frame& fr,
         glm::vec3 c, glm::vec3 h, glm::vec3 col)
{
    house_detail::AppendBasisBox(m, P(fr, c.x, c.y, c.z), fr.r, fr.u, fr.f, h * fr.s, col, 1.0f);
}

void Beam(geometry::MeshData& m, const Frame& fr,
          glm::vec3 p0, glm::vec3 p1, float rad, glm::vec3 col)
{
    house_detail::AppendBeam(m, P(fr, p0.x, p0.y, p0.z), P(fr, p1.x, p1.y, p1.z), rad * fr.s, col);
}

void AppendTexturedSignFace(geometry::MeshData& m, const Frame& fr,
                            const glm::vec3& center, float halfW, float halfH, float zOffset,
                            bool frontFace)
{
    const auto base = static_cast<GLuint>(m.vertices.size());
    const glm::vec3 white{ 1.0f, 1.0f, 1.0f };

    const glm::vec3 bl = P(fr, center.x - halfW, center.y - halfH, center.z + zOffset);
    const glm::vec3 br = P(fr, center.x + halfW, center.y - halfH, center.z + zOffset);
    const glm::vec3 tr = P(fr, center.x + halfW, center.y + halfH, center.z + zOffset);
    const glm::vec3 tl = P(fr, center.x - halfW, center.y + halfH, center.z + zOffset);

    const glm::vec3 n = frontFace ? fr.f : -fr.f;

    // OpenGL / JPEG UV origin is bottom-left; flip U on the back face so text/art is not mirrored.
    const glm::vec2 uvBL = frontFace ? glm::vec2(0.0f, 0.0f) : glm::vec2(1.0f, 0.0f);
    const glm::vec2 uvBR = frontFace ? glm::vec2(1.0f, 0.0f) : glm::vec2(0.0f, 0.0f);
    const glm::vec2 uvTR = frontFace ? glm::vec2(1.0f, 1.0f) : glm::vec2(0.0f, 1.0f);
    const glm::vec2 uvTL = frontFace ? glm::vec2(0.0f, 1.0f) : glm::vec2(1.0f, 1.0f);

    m.vertices.push_back(oph::Vertex{ bl, n, uvBL, white });
    m.vertices.push_back(oph::Vertex{ br, n, uvBR, white });
    m.vertices.push_back(oph::Vertex{ tr, n, uvTR, white });
    m.vertices.push_back(oph::Vertex{ tl, n, uvTL, white });

    if (frontFace)
    {
        m.indices.insert(m.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
    }
    else
    {
        m.indices.insert(m.indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
    }
}

void BuildSpongeBobStatue(const Frame& fr, ParkBuckets& b, const glm::vec3& basePos)
{
    const float stickHalfH = 1.25f;
    const float boxHalfW   = 1.15f;
    const float boxHalfH   = 1.65f;
    const float boxHalfD   = 0.16f;
    const float boxCenterY = stickHalfH * 2.0f + boxHalfH - 0.10f;

    // 45° between +X and +Z in the XZ plane.
    const glm::vec3 signF = glm::normalize(glm::vec3(1.0f, 0.0f, 1.0f));
    const glm::vec3 signU{ 0.0f, 1.0f, 0.0f };
    const glm::vec3 signR = glm::normalize(glm::cross(signU, signF));
    const Frame signFrame{ P(fr, basePos.x, 0.0f, basePos.z), signR, signU, signF, fr.s };

    // Stick anchored into the ground holding the sign box.
    geometry::AppendCylinder(b.wood, P(fr, basePos.x, stickHalfH - 0.05f, basePos.z),
                             0.16f * fr.s, 0.20f * fr.s, stickHalfH * 2.0f, 10,
                             { 0.42f, 0.26f, 0.14f }, true, true);

    // Rectangular yellow sign box aligned to the 45° normal.
    house_detail::AppendBasisBox(b.accent, signFrame.a + signU * (boxCenterY * fr.s),
                                 signR, signU, signF,
                                 glm::vec3(boxHalfW, boxHalfH, boxHalfD) * fr.s,
                                 { 1.0f, 0.94f, 0.22f }, 1.0f);

    // Subtle top beacon/halo in the glow bucket so the statue reads clearly in underwater fog.
    geometry::AppendSphere(b.glow,
                           signFrame.a + signU * ((boxCenterY + boxHalfH + 0.45f) * fr.s),
                           0.24f * fr.s, 8, 10, { 1.0f, 0.92f, 0.45f });

    // Both wide faces textured with spongebob.png.
    AppendTexturedSignFace(b.spongebob, signFrame, { 0.0f, boxCenterY, 0.0f },
                           boxHalfW * 0.98f, boxHalfH * 0.98f, boxHalfD + 0.01f, true);
    AppendTexturedSignFace(b.spongebob, signFrame, { 0.0f, boxCenterY, 0.0f },
                           boxHalfW * 0.98f, boxHalfH * 0.98f, -(boxHalfD + 0.01f), false);
}
} // namespace

void BuildParkPad(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    // Grass border + sandy plaza pad (matches isometric layout in image_f20817.jpg)
    Box(b.ground, fr, { 0.0f, 0.03f, 0.0f }, { 26.0f, 0.05f, 26.0f }, { 0.44f, 0.62f, 0.30f });
    Box(b.ground, fr, { 0.0f, 0.09f, 0.0f }, { 21.5f, 0.05f, 21.5f }, { 0.89f, 0.78f, 0.56f });
}

void BuildFerrisWheel(const ParkBasis& basis, ParkBuckets& b, float spinRad)
{
    const Frame fr = MakeFrame(basis);

    // Base & A-frame legs
    Box(b.metal, fr, { 0.0f, 0.4f, 0.0f }, { 5.2f, 0.4f, 3.6f }, { 0.68f, 0.72f, 0.76f });
    for (int side : { -1, 1 })
    {
        const float z = side * 2.1f;
        Beam(b.metal, fr, { -4.4f, 0.6f, z }, { 0.0f, 10.2f, z }, 0.45f, { 0.76f, 0.80f, 0.84f });
        Beam(b.metal, fr, {  4.4f, 0.6f, z }, { 0.0f, 10.2f, z }, 0.45f, { 0.76f, 0.80f, 0.84f });
    }

    // Outer/inner rims & spokes in local XY plane around hub (0, 10.2, 0)
    const float hubY = 10.2f;
    const float rOuter = 8.4f;
    const float rInner = 5.4f;
    const int spokes = 12;
    const glm::vec3 rimCol{ 0.90f, 0.92f, 0.95f };
    const glm::vec3 cabinCols[6] = {
        { 0.88f, 0.24f, 0.22f }, { 0.95f, 0.78f, 0.14f }, { 0.22f, 0.62f, 0.88f },
        { 0.45f, 0.74f, 0.26f }, { 0.94f, 0.48f, 0.14f }, { 0.64f, 0.36f, 0.84f },
    };

    for (int i = 0; i < spokes; ++i)
    {
        const float a0 = spinRad + (2.0f * kPi * i) / spokes;
        const float a1 = spinRad + (2.0f * kPi * (i + 1)) / spokes;

        const glm::vec3 o0{ std::cos(a0) * rOuter, hubY + std::sin(a0) * rOuter, 0.0f };
        const glm::vec3 o1{ std::cos(a1) * rOuter, hubY + std::sin(a1) * rOuter, 0.0f };
        const glm::vec3 i0{ std::cos(a0) * rInner, hubY + std::sin(a0) * rInner, 0.0f };
        const glm::vec3 i1{ std::cos(a1) * rInner, hubY + std::sin(a1) * rInner, 0.0f };

        for (float z : { -1.6f, 1.6f })
        {
            Beam(b.metal, fr, o0 + glm::vec3(0, 0, z), o1 + glm::vec3(0, 0, z), 0.18f, rimCol);
            Beam(b.metal, fr, i0 + glm::vec3(0, 0, z), i1 + glm::vec3(0, 0, z), 0.14f, rimCol);
            Beam(b.metal, fr, { 0.0f, hubY, z }, o0 + glm::vec3(0, 0, z), 0.14f, rimCol);
        }

        // Hanging cabin (kept upright)
        const glm::vec3 cabC = (o0 + o1) * 0.5f - glm::vec3(0.0f, 1.0f, 0.0f);
        Box(b.accent, fr, cabC, { 0.95f, 0.80f, 1.25f }, cabinCols[i % 6]);
    }

    // Center hub medallion
    geometry::AppendCylinder(b.glow, P(fr, 0.0f, hubY, 1.85f), 1.3f * fr.s, 1.3f * fr.s,
                             0.45f * fr.s, 14, { 1.0f, 0.82f, 0.25f }, true, true);
}

void BuildDropTower(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    Box(b.metal, fr, { 0.0f, 0.4f, 0.0f }, { 3.2f, 0.4f, 3.2f }, { 0.55f, 0.58f, 0.62f });
    Box(b.accent, fr, { 0.0f, 9.5f, 0.0f }, { 1.25f, 9.2f, 1.25f }, { 0.96f, 0.78f, 0.10f });
    Box(b.accent, fr, { 0.0f, 18.8f, 0.0f }, { 2.8f, 0.9f, 2.2f }, { 0.98f, 0.84f, 0.18f });
    // Sliding passenger ring
    Box(b.structure, fr, { 0.0f, 4.2f, 0.0f }, { 2.2f, 0.9f, 2.2f }, { 0.32f, 0.28f, 0.24f });
}

void BuildCarousel(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    geometry::AppendCylinder(b.structure, P(fr, 0.0f, 0.45f, 0.0f),
                             5.2f * fr.s, 5.4f * fr.s, 0.9f * fr.s, 24,
                             { 0.92f, 0.86f, 0.76f }, true, true);
    geometry::AppendCylinder(b.metal, P(fr, 0.0f, 3.2f, 0.0f),
                             1.1f * fr.s, 1.1f * fr.s, 5.2f * fr.s, 14,
                             { 0.85f, 0.72f, 0.38f }, true, true);

    // Striped conical roof
    const int segs = 16;
    const glm::vec3 apex = P(fr, 0.0f, 9.6f, 0.0f);
    const glm::vec3 baseC = P(fr, 0.0f, 5.8f, 0.0f);
    for (int i = 0; i < segs; ++i)
    {
        const float a0 = (2.0f * kPi * i) / segs;
        const float a1 = (2.0f * kPi * (i + 1)) / segs;
        const glm::vec3 p0 = baseC + (fr.r * std::cos(a0) + fr.f * std::sin(a0)) * (5.7f * fr.s);
        const glm::vec3 p1 = baseC + (fr.r * std::cos(a1) + fr.f * std::sin(a1)) * (5.7f * fr.s);
        const glm::vec3 n = glm::normalize(glm::cross(p1 - p0, apex - p0));
        const glm::vec3 col = (i % 2 == 0) ? glm::vec3(0.92f, 0.48f, 0.16f) : glm::vec3(0.98f, 0.96f, 0.92f);
        geometry::AppendFace(b.accent, p0, p1, apex, apex, n, col, { 0.5f, 1.0f });
    }
}

void BuildSwanSpinner(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    geometry::AppendCylinder(b.metal, P(fr, 0.0f, 0.35f, 0.0f),
                             4.2f * fr.s, 4.4f * fr.s, 0.7f * fr.s, 20,
                             { 0.55f, 0.58f, 0.64f }, true, true);
    for (int i = 0; i < 6; ++i)
    {
        const float a = (2.0f * kPi * i) / 6.0f;
        const glm::vec3 c{ std::cos(a) * 2.8f, 1.3f, std::sin(a) * 2.8f };
        Box(b.structure, fr, c, { 0.85f, 0.65f, 1.25f }, { 0.96f, 0.97f, 0.99f });
        Box(b.accent, fr, c + glm::vec3(0.0f, 0.85f, 0.55f), { 0.25f, 0.55f, 0.25f }, { 0.96f, 0.68f, 0.14f });
    }
}

void BuildBumperArena(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    // Floor & orange bumper rail
    Box(b.metal, fr, { 0.0f, 0.15f, 0.0f }, { 9.5f, 0.15f, 6.8f }, { 0.20f, 0.26f, 0.34f });
    const glm::vec3 rail{ 0.95f, 0.46f, 0.10f };
    Box(b.accent, fr, { 0.0f, 0.7f, -6.8f }, { 9.9f, 0.65f, 0.55f }, rail);
    Box(b.accent, fr, { 0.0f, 0.7f,  6.8f }, { 9.9f, 0.65f, 0.55f }, rail);
    Box(b.accent, fr, { -9.5f, 0.7f, 0.0f }, { 0.55f, 0.65f, 7.2f }, rail);
    Box(b.accent, fr, {  9.5f, 0.7f, 0.0f }, { 0.55f, 0.65f, 7.2f }, rail);

    const glm::vec3 carPos[5] = {
        { -4.5f, 0.75f, -2.2f }, { 1.5f, 0.75f, -3.0f }, { 5.2f, 0.75f, 1.8f },
        { -1.8f, 0.75f,  2.8f }, { 2.8f, 0.75f,  0.4f },
    };
    const glm::vec3 carCols[5] = {
        { 0.22f, 0.52f, 0.88f }, { 0.46f, 0.76f, 0.24f }, { 0.94f, 0.66f, 0.12f },
        { 0.88f, 0.24f, 0.22f }, { 0.58f, 0.28f, 0.78f },
    };
    for (int i = 0; i < 5; ++i)
    {
        Box(b.accent, fr, carPos[i], { 1.45f, 0.55f, 1.05f }, carCols[i]);
    }
}

void BuildCircusTent(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    geometry::AppendCylinder(b.structure, P(fr, 0.0f, 2.4f, 0.0f),
                             4.8f * fr.s, 4.8f * fr.s, 4.8f * fr.s, 16,
                             { 0.84f, 0.20f, 0.30f }, true, true);

    const int segs = 12;
    const glm::vec3 apex = P(fr, 0.0f, 9.5f, 0.0f);
    const glm::vec3 baseC = P(fr, 0.0f, 4.8f, 0.0f);
    for (int i = 0; i < segs; ++i)
    {
        const float a0 = (2.0f * kPi * i) / segs;
        const float a1 = (2.0f * kPi * (i + 1)) / segs;
        const glm::vec3 p0 = baseC + (fr.r * std::cos(a0) + fr.f * std::sin(a0)) * (5.3f * fr.s);
        const glm::vec3 p1 = baseC + (fr.r * std::cos(a1) + fr.f * std::sin(a1)) * (5.3f * fr.s);
        const glm::vec3 n = glm::normalize(glm::cross(p1 - p0, apex - p0));
        const glm::vec3 col = (i % 2 == 0) ? glm::vec3(0.86f, 0.16f, 0.26f) : glm::vec3(0.98f, 0.96f, 0.96f);
        geometry::AppendFace(b.accent, p0, p1, apex, apex, n, col, { 0.5f, 1.0f });
    }
}

void BuildStallRow(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    for (int i = 0; i < 3; ++i)
    {
        const float x = (i - 1) * 4.4f;
        Box(b.structure, fr, { x, 1.6f, 0.0f }, { 1.7f, 1.6f, 1.5f }, { 0.86f, 0.22f, 0.20f });
        Box(b.accent, fr, { x, 3.35f, 0.15f }, { 1.85f, 0.25f, 1.7f }, { 0.98f, 0.96f, 0.92f });
    }
}

void BuildParkProps(const ParkBasis& basis, ParkBuckets& b)
{
    const Frame fr = MakeFrame(basis);
    const glm::vec3 statueSpots[5] = {
        { -20.0f, 0.0f, -14.0f }, { -8.0f, 0.0f, -20.0f }, { 18.0f, 0.0f, -12.0f },
        {  21.0f, 0.0f,   6.0f }, {  7.0f, 0.0f,  15.0f },
    };
    for (const glm::vec3& s : statueSpots)
    {
        BuildSpongeBobStatue(fr, b, s);
    }

    const glm::vec3 lampSpots[3] = {
        { -16.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, -4.0f }, { 14.0f, 0.0f, 10.0f },
    };
    for (const glm::vec3& l : lampSpots)
    {
        geometry::AppendCylinder(b.metal, P(fr, l.x, 2.8f, l.z), 0.18f * fr.s, 0.24f * fr.s,
                                 5.6f * fr.s, 8, { 0.22f, 0.25f, 0.28f }, true, true);
        geometry::AppendSphere(b.glow, P(fr, l.x, 5.8f, l.z), 0.55f * fr.s, 8, 10,
                               { 1.0f, 0.88f, 0.55f });
    }
}
} // namespace bb