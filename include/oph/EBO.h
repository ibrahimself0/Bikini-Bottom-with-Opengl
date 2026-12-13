#pragma once

#include <glad/glad.h>

namespace oph
{
// RAII wrapper around an OpenGL element buffer object
// (GL_ELEMENT_ARRAY_BUFFER), a.k.a. index buffer.
//
// Important: bind the EBO while the owning VAO is bound, otherwise the VAO
// will not remember it and glDrawElements will read the wrong buffer.
class EBO
{
public:
    EBO();
    EBO(const GLuint* indices, GLsizeiptr sizeInBytes, GLenum usage = GL_STATIC_DRAW);
    ~EBO();

    EBO(const EBO&) = delete;
    EBO& operator=(const EBO&) = delete;
    EBO(EBO&& other) noexcept;
    EBO& operator=(EBO&& other) noexcept;

    void SetData(const GLuint* indices, GLsizeiptr sizeInBytes, GLenum usage = GL_STATIC_DRAW);
    void Bind() const;
    static void Unbind();
    void Delete();

    GLuint GetID() const { return id_; }
    GLsizeiptr GetSize() const { return size_; }

private:
    GLuint id_ = 0;
    GLsizeiptr size_ = 0;
};
} // namespace oph
