#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

#include <oph/Vertex.h>

namespace bb::geometry
{
// Intermediate CPU-side mesh description. Zone builders use these helpers to
// author geometry by hand before uploading it into an oph::Mesh.
struct MeshData
{
    std::vector<oph::Vertex> vertices;
    std::vector<GLuint> indices;

    std::size_t VertexCount() const { return vertices.size(); }
    std::size_t IndexCount() const { return indices.size(); }
    bool Empty() const { return indices.empty(); }
};

void AppendFace(MeshData& mesh,
                const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color,
                const glm::vec2& uvScale = { 1.0f, 1.0f });

// Axis-aligned box from two opposite corners; UVs repeat by uvScale (world units per tile).
void AppendBox(MeshData& mesh, const glm::vec3& min, const glm::vec3& max,
               const glm::vec3& color, float uvTileSize = 2.0f);

// UV sphere centered at `center`.
void AppendSphere(MeshData& mesh, const glm::vec3& center, float radius,
                  int rings, int sectors, const glm::vec3& color);

// Ellipsoid (useful for cartoonish organic shapes and vehicle hulls).
void AppendEllipsoid(MeshData& mesh, const glm::vec3& center, const glm::vec3& radii,
                     int rings, int sectors, const glm::vec3& color);

// Vertical cylinder/cone centered at `center` with total height `height`.
void AppendCylinder(MeshData& mesh, const glm::vec3& center, float bottomRadius,
                    float topRadius, float height, int sectors, const glm::vec3& color,
                    bool capBottom = true, bool capTop = true);

void AppendCone(MeshData& mesh, const glm::vec3& center, float radius,
                float height, int sectors, const glm::vec3& color);

void AppendTorus(MeshData& mesh, const glm::vec3& center, float majorRadius,
                 float minorRadius, int majorSegments, int minorSegments,
                 const glm::vec3& color);

// Irregular boulder created by displacing a sphere with deterministic noise.
void AppendRock(MeshData& mesh, const glm::vec3& center, const glm::vec3& radii,
                int seed, const glm::vec3& color);

// Single two-triangle quad with an explicit normal (used for surface planes and sprites).
void AppendQuad(MeshData& mesh,
                const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color,
                const glm::vec2& uvScale = { 1.0f, 1.0f });

// Convenience builders returning a ready-to-upload mesh.
MeshData MakeBox(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color);
MeshData MakeSphere(const glm::vec3& center, float radius, const glm::vec3& color);
MeshData MakeCylinder(const glm::vec3& center, float radius, float height, const glm::vec3& color);
MeshData MakeRock(const glm::vec3& center, const glm::vec3& radii, int seed, const glm::vec3& color);
MeshData MakePlane(float halfSize, int divisions, const glm::vec3& color, float uvTileSize);
} // namespace bb::geometry
