#include <oph/Mesh.h>

#include <stdexcept>
#include <utility>

namespace oph
{
Mesh::Mesh() = default;

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices, GLenum usage)
{
    SetData(vertices, indices, usage);
}

Mesh::~Mesh()
{
    Delete();
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(std::move(other.vao_)),
      vbo_(std::move(other.vbo_)),
      ebo_(std::move(other.ebo_)),
      indexCount_(other.indexCount_),
      vertexCapacity_(other.vertexCapacity_)
{
    other.indexCount_ = 0;
    other.vertexCapacity_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        vao_ = std::move(other.vao_);
        vbo_ = std::move(other.vbo_);
        ebo_ = std::move(other.ebo_);
        indexCount_ = other.indexCount_;
        vertexCapacity_ = other.vertexCapacity_;
        other.indexCount_ = 0;
        other.vertexCapacity_ = 0;
    }
    return *this;
}

void Mesh::SetData(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
                   GLenum usage)
{
    const GLsizeiptr vertexBytes = static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex));
    const GLsizeiptr indexBytes = static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint));

    // The VAO records the EBO that is bound while it is active, so bind the
    // VAO before uploading the index data.
    vao_.Bind();
    vbo_.SetData(vertices.data(), vertexBytes, usage);
    ebo_.SetData(indices.data(), indexBytes, usage);

    const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
    vao_.LinkAttrib(vbo_, 0, 3, GL_FLOAT, stride,
                    reinterpret_cast<const void*>(offsetof(Vertex, position)));
    vao_.LinkAttrib(vbo_, 1, 3, GL_FLOAT, stride,
                    reinterpret_cast<const void*>(offsetof(Vertex, normal)));
    vao_.LinkAttrib(vbo_, 2, 2, GL_FLOAT, stride,
                    reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));
    vao_.LinkAttrib(vbo_, 3, 3, GL_FLOAT, stride,
                    reinterpret_cast<const void*>(offsetof(Vertex, color)));
    vao_.Unbind();

    vertexCapacity_ = vertexBytes;
    indexCount_ = static_cast<GLsizei>(indices.size());
}

void Mesh::UpdateVertices(const std::vector<Vertex>& vertices)
{
    const GLsizeiptr vertexBytes = static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex));
    if (vertexBytes != vertexCapacity_)
    {
        throw std::runtime_error(
            "Mesh::UpdateVertices: vertex count must match the last SetData() call");
    }
    if (vertexBytes == 0)
    {
        return;
    }

    vbo_.Update(vertices.data(), vertexBytes);
}

void Mesh::Draw() const
{
    if (indexCount_ == 0)
    {
        return;
    }

    vao_.Bind();
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    vao_.Unbind();
}

void Mesh::Delete()
{
    vao_.Delete();
    vbo_.Delete();
    ebo_.Delete();
    indexCount_ = 0;
    vertexCapacity_ = 0;
}
} // namespace oph
