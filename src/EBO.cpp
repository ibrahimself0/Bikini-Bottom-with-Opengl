#include <oph/EBO.h>

#include <stdexcept>

namespace oph
{
EBO::EBO()
{
    glGenBuffers(1, &id_);
}

EBO::EBO(const GLuint* indices, GLsizeiptr sizeInBytes, GLenum usage)
{
    glGenBuffers(1, &id_);
    SetData(indices, sizeInBytes, usage);
}

EBO::~EBO()
{
    Delete();
}

EBO::EBO(EBO&& other) noexcept
    : id_(other.id_), size_(other.size_)
{
    other.id_ = 0;
    other.size_ = 0;
}

EBO& EBO::operator=(EBO&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        id_ = other.id_;
        size_ = other.size_;
        other.id_ = 0;
        other.size_ = 0;
    }
    return *this;
}

void EBO::SetData(const GLuint* indices, GLsizeiptr sizeInBytes, GLenum usage)
{
    if (sizeInBytes < 0)
    {
        throw std::invalid_argument("EBO::SetData: size must not be negative");
    }

    Bind();
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeInBytes, indices, usage);
    size_ = sizeInBytes;
}

void EBO::Bind() const
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id_);
}

void EBO::Unbind()
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void EBO::Delete()
{
    if (id_ != 0)
    {
        glDeleteBuffers(1, &id_);
        id_ = 0;
    }
    size_ = 0;
}
} // namespace oph
