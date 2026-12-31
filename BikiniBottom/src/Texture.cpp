#include <bb/Texture.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

#ifdef BB_HAS_ZLIB
#include <zlib.h>
#endif

namespace bb
{
namespace
{
std::uint32_t ReadBE32(const std::vector<unsigned char>& data, std::size_t offset)
{
    if (offset + 4 > data.size())
    {
        throw std::runtime_error("Texture: truncated PNG");
    }
    return (static_cast<std::uint32_t>(data[offset]) << 24)
         | (static_cast<std::uint32_t>(data[offset + 1]) << 16)
         | (static_cast<std::uint32_t>(data[offset + 2]) << 8)
         | static_cast<std::uint32_t>(data[offset + 3]);
}

// Inflate DEFLATE stored blocks (BTYPE=00). Sufficient for PNGs written by our
// generator when zlib is not linked; when zlib is present we use uncompress().
std::vector<unsigned char> InflateStored(const std::vector<unsigned char>& zlibData, std::size_t expectedSize)
{
    if (zlibData.size() < 6)
    {
        throw std::runtime_error("Texture: invalid zlib stream");
    }
    std::size_t pos = 2; // skip zlib CMF / FLG header
    std::vector<unsigned char> output;
    output.reserve(expectedSize);

    bool final = false;
    while (!final)
    {
        if (pos + 5 > zlibData.size())
        {
            throw std::runtime_error("Texture: truncated DEFLATE block");
        }
        const unsigned char header = zlibData[pos++];
        final = (header & 0x01u) != 0;
        const unsigned int type = (header >> 1) & 0x03u;
        const std::uint16_t len = static_cast<std::uint16_t>(zlibData[pos] | (zlibData[pos + 1] << 8));
        const std::uint16_t nlen = static_cast<std::uint16_t>(zlibData[pos + 2] | (zlibData[pos + 3] << 8));
        pos += 4;
        if (type != 0 || (static_cast<std::uint16_t>(~len) != nlen))
        {
            throw std::runtime_error("Texture: unsupported compressed DEFLATE block (link zlib)");
        }
        if (pos + len > zlibData.size())
        {
            throw std::runtime_error("Texture: truncated DEFLATE payload");
        }
        output.insert(output.end(), zlibData.begin() + static_cast<std::ptrdiff_t>(pos),
                      zlibData.begin() + static_cast<std::ptrdiff_t>(pos + len));
        pos += len;
    }
    return output;
}

int PaethPredictor(int a, int b, int c)
{
    const int p = a + b - c;
    const int pa = std::abs(p - a);
    const int pb = std::abs(p - b);
    const int pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

struct DecodedPNG
{
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> pixels; // RGBA, top-to-bottom
};

DecodedPNG DecodePNG(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Texture: could not open file: " + path);
    }
    const std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)),
                                          std::istreambuf_iterator<char>());
    static const unsigned char kSignature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
    if (data.size() < 8 || std::memcmp(data.data(), kSignature, 8) != 0)
    {
        throw std::runtime_error("Texture: not a PNG file: " + path);
    }

    DecodedPNG result;
    std::vector<unsigned char> compressed;
    std::size_t offset = 8;
    bool haveHeader = false;
    int colorType = -1;
    int bitDepth = -1;
    int interlace = -1;

    while (offset + 8 <= data.size())
    {
        const std::uint32_t length = ReadBE32(data, offset);
        const std::string tag(reinterpret_cast<const char*>(data.data() + offset + 4), 4);
        const std::size_t payload = offset + 8;
        if (payload + length + 4 > data.size())
        {
            throw std::runtime_error("Texture: truncated PNG chunk: " + path);
        }
        if (tag == "IHDR")
        {
            if (length < 13)
            {
                throw std::runtime_error("Texture: bad IHDR: " + path);
            }
            result.width = static_cast<int>(ReadBE32(data, payload));
            result.height = static_cast<int>(ReadBE32(data, payload + 4));
            bitDepth = data[payload + 8];
            colorType = data[payload + 9];
            interlace = data[payload + 12];
            haveHeader = true;
        }
        else if (tag == "IDAT")
        {
            compressed.insert(compressed.end(), data.begin() + static_cast<std::ptrdiff_t>(payload),
                              data.begin() + static_cast<std::ptrdiff_t>(payload + length));
        }
        else if (tag == "IEND")
        {
            break;
        }
        offset = payload + length + 4;
    }

    if (!haveHeader || compressed.empty())
    {
        throw std::runtime_error("Texture: incomplete PNG: " + path);
    }
    if (bitDepth != 8 || (colorType != 2 && colorType != 6) || interlace != 0)
    {
        throw std::runtime_error("Texture: only 8-bit non-interlaced RGB/RGBA PNGs are supported: " + path);
    }

    const int srcChannels = (colorType == 6) ? 4 : 3;
    const std::size_t rowBytes = static_cast<std::size_t>(result.width) * srcChannels;
    const std::size_t rawSize = (rowBytes + 1) * static_cast<std::size_t>(result.height);

#ifdef BB_HAS_ZLIB
    std::vector<unsigned char> raw(rawSize);
    uLongf outSize = static_cast<uLongf>(rawSize);
    const int status = uncompress(raw.data(), &outSize, compressed.data(),
                                  static_cast<uLong>(compressed.size()));
    if (status != Z_OK || outSize != rawSize)
    {
        throw std::runtime_error("Texture: zlib inflate failed: " + path);
    }
#else
    const std::vector<unsigned char> raw = InflateStored(compressed, rawSize);
    if (raw.size() != rawSize)
    {
        throw std::runtime_error("Texture: unexpected inflated size: " + path);
    }
#endif

    result.channels = 4;
    result.pixels.resize(static_cast<std::size_t>(result.width) * result.height * 4);
    std::vector<unsigned char> previousRow(rowBytes, 0);
    std::vector<unsigned char> currentRow(rowBytes, 0);

    for (int y = 0; y < result.height; ++y)
    {
        const unsigned char filter = raw[static_cast<std::size_t>(y) * (rowBytes + 1)];
        const unsigned char* src = raw.data() + static_cast<std::size_t>(y) * (rowBytes + 1) + 1;
        for (std::size_t i = 0; i < rowBytes; ++i)
        {
            const int left = i >= static_cast<std::size_t>(srcChannels)
                           ? static_cast<int>(currentRow[i - srcChannels]) : 0;
            const int up = static_cast<int>(previousRow[i]);
            const int upLeft = i >= static_cast<std::size_t>(srcChannels)
                             ? static_cast<int>(previousRow[i - srcChannels]) : 0;
            int value = static_cast<int>(src[i]);
            switch (filter)
            {
                case 0: break;
                case 1: value += left; break;
                case 2: value += up; break;
                case 3: value += (left + up) / 2; break;
                case 4: value += PaethPredictor(left, up, upLeft); break;
                default: throw std::runtime_error("Texture: unsupported PNG filter: " + path);
            }
            currentRow[i] = static_cast<unsigned char>(value & 0xFFu);
        }
        previousRow = currentRow;

        // Flip vertically while expanding to RGBA so GL texture (0,0) is bottom-left.
        const int glY = result.height - 1 - y;
        for (int x = 0; x < result.width; ++x)
        {
            const std::size_t srcIndex = static_cast<std::size_t>(x) * srcChannels;
            const std::size_t dstIndex = (static_cast<std::size_t>(glY) * result.width + x) * 4;
            result.pixels[dstIndex + 0] = currentRow[srcIndex + 0];
            result.pixels[dstIndex + 1] = currentRow[srcIndex + 1];
            result.pixels[dstIndex + 2] = currentRow[srcIndex + 2];
            result.pixels[dstIndex + 3] = (srcChannels == 4) ? currentRow[srcIndex + 3] : 255;
        }
    }
    return result;
}
} // namespace

Texture::Texture(const std::string& path, bool repeat, bool mipmap)
{
    Load(path, repeat, mipmap);
}

Texture::~Texture()
{
    Delete();
}

Texture::Texture(Texture&& other) noexcept
    : id_(other.id_), width_(other.width_), height_(other.height_)
{
    other.id_ = 0;
    other.width_ = 0;
    other.height_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other)
    {
        Delete();
        id_ = other.id_;
        width_ = other.width_;
        height_ = other.height_;
        other.id_ = 0;
        other.width_ = 0;
        other.height_ = 0;
    }
    return *this;
}

void Texture::Load(const std::string& path, bool repeat, bool mipmap)
{
    const DecodedPNG png = DecodePNG(path);

    Delete();
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, png.width, png.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, png.pixels.data());
    if (mipmap)
    {
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    width_ = png.width;
    height_ = png.height;
}

Texture Texture::SolidWhite()
{
    Texture texture;
    const unsigned char white[4] = { 255, 255, 255, 255 };
    glGenTextures(1, &texture.id_);
    glBindTexture(GL_TEXTURE_2D, texture.id_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    texture.width_ = 1;
    texture.height_ = 1;
    return texture;
}

Texture Texture::CubeMap(const std::string& directory)
{
    static const char* kFaces[6] = { "px.png", "nx.png", "py.png", "ny.png", "pz.png", "nz.png" };
    Texture texture;
    glGenTextures(1, &texture.id_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture.id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (int face = 0; face < 6; ++face)
    {
        const DecodedPNG png = DecodePNG(directory + "/" + kFaces[face]);
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA8,
                     png.width, png.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, png.pixels.data());
        texture.width_ = png.width;
        texture.height_ = png.height;
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return texture;
}

void Texture::Bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id_);
}

void Texture::BindCube(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
}

void Texture::Delete()
{
    if (id_ != 0)
    {
        glDeleteTextures(1, &id_);
        id_ = 0;
    }
}
} // namespace bb
