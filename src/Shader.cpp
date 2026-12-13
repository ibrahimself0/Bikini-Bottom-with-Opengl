#include <oph/Shader.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace oph
{
namespace
{
std::string ShaderLog(GLuint object, bool isProgram)
{
    GLint length = 0;
    if (isProgram)
    {
        glGetProgramiv(object, GL_INFO_LOG_LENGTH, &length);
    }
    else
    {
        glGetShaderiv(object, GL_INFO_LOG_LENGTH, &length);
    }

    if (length <= 1)
    {
        return "(no log)";
    }

    std::vector<char> log(static_cast<std::size_t>(length));
    if (isProgram)
    {
        glGetProgramInfoLog(object, length, nullptr, log.data());
    }
    else
    {
        glGetShaderInfoLog(object, length, nullptr, log.data());
    }
    return std::string(log.data());
}
} // namespace

Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
    const std::string vertexSource = ReadFile(vertexPath);
    const std::string fragmentSource = ReadFile(fragmentPath);

    const GLuint vertexShader = Compile(GL_VERTEX_SHADER, vertexSource, vertexPath);
    GLuint fragmentShader = 0;
    try
    {
        fragmentShader = Compile(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
    }
    catch (...)
    {
        glDeleteShader(vertexShader);
        throw;
    }

    id_ = glCreateProgram();
    glAttachShader(id_, vertexShader);
    glAttachShader(id_, fragmentShader);
    glLinkProgram(id_);

    // The program keeps its own linked copy of the code.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    try
    {
        CheckLink(id_, vertexPath, fragmentPath);
    }
    catch (...)
    {
        glDeleteProgram(id_);
        id_ = 0;
        throw;
    }
}

Shader::~Shader()
{
    Delete();
}

Shader::Shader(Shader&& other) noexcept
    : id_(other.id_), uniformCache_(std::move(other.uniformCache_))
{
    other.id_ = 0;
    other.uniformCache_.clear();
}

Shader& Shader::operator=(Shader&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        id_ = other.id_;
        uniformCache_ = std::move(other.uniformCache_);
        other.id_ = 0;
        other.uniformCache_.clear();
    }
    return *this;
}

void Shader::Activate() const
{
    glUseProgram(id_);
}

void Shader::Delete()
{
    if (id_ != 0)
    {
        glDeleteProgram(id_);
        id_ = 0;
    }
    uniformCache_.clear();
}

GLint Shader::GetUniformLocation(const char* name) const
{
    if (name == nullptr)
    {
        return -1;
    }

    const auto it = uniformCache_.find(name);
    if (it != uniformCache_.end())
    {
        return it->second;
    }

    const GLint location = glGetUniformLocation(id_, name);
    uniformCache_.emplace(name, location);
    return location;
}

void Shader::SetBool(const char* name, bool value) const
{
    glUniform1i(GetUniformLocation(name), value ? 1 : 0);
}

void Shader::SetInt(const char* name, int value) const
{
    glUniform1i(GetUniformLocation(name), value);
}

void Shader::SetFloat(const char* name, float value) const
{
    glUniform1f(GetUniformLocation(name), value);
}

void Shader::SetVec2(const char* name, const glm::vec2& value) const
{
    glUniform2fv(GetUniformLocation(name), 1, &value[0]);
}

void Shader::SetVec3(const char* name, const glm::vec3& value) const
{
    glUniform3fv(GetUniformLocation(name), 1, &value[0]);
}

void Shader::SetVec4(const char* name, const glm::vec4& value) const
{
    glUniform4fv(GetUniformLocation(name), 1, &value[0]);
}

void Shader::SetMat3(const char* name, const glm::mat3& value) const
{
    glUniformMatrix3fv(GetUniformLocation(name), 1, GL_FALSE, &value[0][0]);
}

void Shader::SetMat4(const char* name, const glm::mat4& value) const
{
    glUniformMatrix4fv(GetUniformLocation(name), 1, GL_FALSE, &value[0][0]);
}

std::string Shader::ReadFile(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error(std::string("Shader: could not open file: ") + path);
    }

    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

GLuint Shader::Compile(GLenum type, const std::string& source, const char* label)
{
    const GLuint shader = glCreateShader(type);
    const char* code = source.c_str();
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE)
    {
        const std::string log = ShaderLog(shader, false);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compile error in ") + label + ":\n" + log);
    }

    return shader;
}

void Shader::CheckLink(GLuint program, const char* vertexPath, const char* fragmentPath)
{
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE)
    {
        const std::string log = ShaderLog(program, true);
        throw std::runtime_error(std::string("Shader link error (") + vertexPath + ", " +
                                 fragmentPath + "):\n" + log);
    }
}
} // namespace oph
