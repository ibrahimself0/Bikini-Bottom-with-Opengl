#pragma once

#include <glad/glad.h>

namespace oph
{
class VBO;

// RAII wrapper around an OpenGL vertex array object.
//
// A VAO stores:
//   * which VBO feeds each shader input, and how to read it (format, stride, offset)
//   * which attributes are enabled
//   * the currently bound EBO
//
// LinkAttrib() must be called while this VAO is bound.
class VAO
{
public:
    VAO();
    ~VAO();

    VAO(const VAO&) = delete;
    VAO& operator=(const VAO&) = delete;
    VAO(VAO&& other) noexcept;
    VAO& operator=(VAO&& other) noexcept;

    // Describes one attribute and enables it.
    //   layout          matches layout(location = N) in the vertex shader
    //   componentCount  1..4 (vec3 -> 3)
    //   type            GL_FLOAT for Vertex fields
    //   strideInBytes   sizeof(Vertex)
    //   offset          reinterpret_cast<const void*>(offsetof(Vertex, field))
    void LinkAttrib(const VBO& vbo, GLuint layout, GLint componentCount, GLenum type,
                    GLsizei strideInBytes, const void* offset);

    void Bind() const;
    static void Unbind();
    void Delete();

    GLuint GetID() const { return id_; }

private:
    GLuint id_ = 0;
};
} // namespace oph
