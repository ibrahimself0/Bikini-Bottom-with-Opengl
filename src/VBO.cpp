#include <oph/VBO.h>

#include <stdexcept>

namespace oph
{
VBO::VBO()
{
    glGenBuffers(1, &id_);
}

VBO::VBO(const void* data, GLsizeiptr sizeInBytes, GLenum usage)
{
    glGenBuffers(1, &id_);
    SetData(data, sizeInBytes, usage);
}

VBO::~VBO()
{
    Delete();
}

VBO::VBO(VBO&& other) noexcept
    : id_(other.id_), size_(other.size_)
{
    other.id_ = 0;
    other.size_ = 0;
}

VBO& VBO::operator=(VBO&& other) noexcept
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

void VBO::SetData(const void* data, GLsizeiptr sizeInBytes, GLenum usage)
{
    if (sizeInBytes < 0)
    {
        throw std::invalid_argument("VBO::SetData: size must not be negative");
    }

    Bind();
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, data, usage);
    size_ = sizeInBytes;
}

void VBO::Update(const void* data, GLsizeiptr sizeInBytes, GLintptr offsetInBytes)
{
    if (sizeInBytes < 0 || offsetInBytes < 0 || offsetInBytes + sizeInBytes > size_)
    {
        throw std::out_of_range("VBO::Update: write exceeds the allocated buffer size");
    }

    Bind();
    glBufferSubData(GL_ARRAY_BUFFER, offsetInBytes, sizeInBytes, data);
}

void VBO::Bind() const
{
    glBindBuffer(GL_ARRAY_BUFFER, id_);
}

void VBO::Unbind()
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void VBO::Delete()
{
    if (id_ != 0)
    {
        glDeleteBuffers(1, &id_);
        id_ = 0;
    }
    size_ = 0;
}
} // namespace oph
