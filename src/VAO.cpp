#include <oph/VAO.h>

#include <oph/VBO.h>

namespace oph
{
VAO::VAO()
{
    glGenVertexArrays(1, &id_);
}

VAO::~VAO()
{
    Delete();
}

VAO::VAO(VAO&& other) noexcept
    : id_(other.id_)
{
    other.id_ = 0;
}

VAO& VAO::operator=(VAO&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        id_ = other.id_;
        other.id_ = 0;
    }
    return *this;
}

void VAO::LinkAttrib(const VBO& vbo, GLuint layout, GLint componentCount, GLenum type,
                     GLsizei strideInBytes, const void* offset)
{
    vbo.Bind();
    glVertexAttribPointer(layout, componentCount, type, GL_FALSE, strideInBytes, offset);
    glEnableVertexAttribArray(layout);
    VBO::Unbind();
}

void VAO::Bind() const
{
    glBindVertexArray(id_);
}

void VAO::Unbind()
{
    glBindVertexArray(0);
}

void VAO::Delete()
{
    if (id_ != 0)
    {
        glDeleteVertexArrays(1, &id_);
        id_ = 0;
    }
}
} // namespace oph
