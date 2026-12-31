#pragma once

#include <glad/glad.h>

#include <string>

namespace bb
{
// RAII wrapper around an OpenGL 2D texture.
// Supports the 8-bit RGB/RGBA PNG files produced by tools/generate_textures.py
// (full PNG decode via zlib when available, stored-DEFLATE decode built in).
class Texture
{
public:
    Texture() = default;
    Texture(const std::string& path, bool repeat = true, bool mipmap = true);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    void Load(const std::string& path, bool repeat = true, bool mipmap = true);
    static Texture SolidWhite();
    // Loads px/nx/py/ny/pz/nz.png from `directory` into a GL_TEXTURE_CUBE_MAP.
    static Texture CubeMap(const std::string& directory);
    void Bind(unsigned int unit) const;
    void BindCube(unsigned int unit) const;
    void Delete();

    GLuint ID() const { return id_; }
    bool IsValid() const { return id_ != 0; }
    int Width() const { return width_; }
    int Height() const { return height_; }

private:
    GLuint id_ = 0;
    int width_ = 0;
    int height_ = 0;
};
} // namespace bb
