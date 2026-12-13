#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

namespace oph
{
// RAII wrapper around a linked GLSL program.
//
// Compile/link failures and missing files throw std::runtime_error with the
// driver's log, instead of silently rendering nothing.
//
// Uniform setters assume this program is active:
//     shader.Activate();
//     shader.SetMat4("uModel", model);
class Shader
{
public:
    Shader(const char* vertexPath, const char* fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void Activate() const;
    void Delete();

    GLuint GetID() const { return id_; }

    // Cached glGetUniformLocation. Returns -1 if the uniform does not exist
    // (e.g. the compiler optimized it away), which GL safely ignores.
    GLint GetUniformLocation(const char* name) const;

    void SetBool(const char* name, bool value) const;
    void SetInt(const char* name, int value) const;
    void SetFloat(const char* name, float value) const;
    void SetVec2(const char* name, const glm::vec2& value) const;
    void SetVec3(const char* name, const glm::vec3& value) const;
    void SetVec4(const char* name, const glm::vec4& value) const;
    void SetMat3(const char* name, const glm::mat3& value) const;
    void SetMat4(const char* name, const glm::mat4& value) const;

private:
    static std::string ReadFile(const char* path);
    static GLuint Compile(GLenum type, const std::string& source, const char* label);
    static void CheckLink(GLuint program, const char* vertexPath, const char* fragmentPath);

    GLuint id_ = 0;
    mutable std::unordered_map<std::string, GLint> uniformCache_;
};
} // namespace oph
