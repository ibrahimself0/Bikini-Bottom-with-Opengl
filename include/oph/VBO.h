#pragma once

#include <glad/glad.h>

namespace oph
{
// Thin RAII wrapper around an OpenGL vertex buffer object (GL_ARRAY_BUFFER).
//
// The VBO only owns raw bytes. A VAO decides how those bytes are interpreted.
// Copying is disabled; moving transfers ownership of the GL name.
class VBO
{
public:
    VBO();
    VBO(const void* data, GLsizeiptr sizeInBytes, GLenum usage = GL_STATIC_DRAW);
    ~VBO();

    VBO(const VBO&) = delete;
    VBO& operator=(const VBO&) = delete;
    VBO(VBO&& other) noexcept;
    VBO& operator=(VBO&& other) noexcept;

    // Allocates storage (glBufferData) and uploads the data. Replaces old contents.
    void SetData(const void* data, GLsizeiptr sizeInBytes, GLenum usage = GL_STATIC_DRAW);

    // Overwrites part of the existing allocation (glBufferSubData).
    // Throws std::out_of_range if the write would exceed the allocated size.
    void Update(const void* data, GLsizeiptr sizeInBytes, GLintptr offsetInBytes = 0);

    void Bind() const;
    static void Unbind();

    // Deletes the GL buffer and resets the handle. Safe to call more than once.
    void Delete();

    GLuint GetID() const { return id_; }
    GLsizeiptr GetSize() const { return size_; }

private:
    GLuint id_ = 0;
    GLsizeiptr size_ = 0;
};
} // namespace oph
