#pragma once

#include <glad/glad.h>

#include <cstddef>
#include <vector>

#include <oph/EBO.h>
#include <oph/VAO.h>
#include <oph/VBO.h>
#include <oph/Vertex.h>

namespace oph
{
// Owns a VAO + VBO + EBO and knows how to draw indexed triangles.
//
// Typical use:
//     Mesh mesh(vertices, indices);          // static geometry
//     mesh.Draw();
//
//     Mesh dynamic(vertices, indices, GL_DYNAMIC_DRAW);
//     dynamic.UpdateVertices(newVertices);   // same vertex count as above
//
// Copying is disabled because the three GL handles must stay unique.
class Mesh
{
public:
    Mesh();
    Mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
         GLenum usage = GL_STATIC_DRAW);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // Uploads geometry and configures the four Vertex attributes.
    // Can be called again on the same Mesh to replace its contents.
    void SetData(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
                 GLenum usage = GL_STATIC_DRAW);

    // Uploads new vertex data into the existing allocation (glBufferSubData).
    // Requires exactly the same vertex count as the last SetData() call.
    void UpdateVertices(const std::vector<Vertex>& vertices);

    void Draw() const;
    void Delete();

    GLsizei GetIndexCount() const { return indexCount_; }
    bool IsValid() const { return indexCount_ > 0; }

private:
    VAO vao_;
    VBO vbo_;
    EBO ebo_;
    GLsizei indexCount_ = 0;
    GLsizeiptr vertexCapacity_ = 0;
};
} // namespace oph
