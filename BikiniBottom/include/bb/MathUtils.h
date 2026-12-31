#pragma once

#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>

namespace bb::math
{
inline float Clamp(float value, float lo, float hi) { return glm::clamp(value, lo, hi); }
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
inline glm::vec2 Lerp(const glm::vec2& a, const glm::vec2& b, float t) { return glm::mix(a, b, t); }
inline glm::vec3 Lerp(const glm::vec3& a, const glm::vec3& b, float t) { return glm::mix(a, b, t); }

inline float SmoothStep(float edge0, float edge1, float x)
{
    const float t = Clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Deterministic hash / periodic value noise so terrain and props are identical
// on every machine and every run.
inline float Hash2(int x, int y, int seed = 0)
{
    std::uint32_t n = static_cast<std::uint32_t>(x) * 374761393u
                    + static_cast<std::uint32_t>(y) * 668265263u
                    + static_cast<std::uint32_t>(seed) * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>((n ^ (n >> 16)) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
}

inline float ValueNoise(float x, float y, int period, int seed = 0)
{
    const int xi = static_cast<int>(std::floor(x));
    const int yi = static_cast<int>(std::floor(y));
    const float xf = x - static_cast<float>(xi);
    const float yf = y - static_cast<float>(yi);
    const float u = xf * xf * (3.0f - 2.0f * xf);
    const float v = yf * yf * (3.0f - 2.0f * yf);
    auto sample = [period, seed](int ix, int iy)
    {
        int px = ((ix % period) + period) % period;
        int py = ((iy % period) + period) % period;
        return Hash2(px, py, seed);
    };
    const float a = sample(xi, yi);
    const float b = sample(xi + 1, yi);
    const float c = sample(xi, yi + 1);
    const float d = sample(xi + 1, yi + 1);
    return (a * (1.0f - u) + b * u) * (1.0f - v) + (c * (1.0f - u) + d * u) * v;
}

inline float Fbm(float x, float y, int basePeriod, int octaves, int seed = 0)
{
    float total = 0.0f;
    float amp = 1.0f;
    float norm = 0.0f;
    int period = basePeriod;
    for (int i = 0; i < octaves; ++i)
    {
        total += amp * ValueNoise(x * static_cast<float>(period), y * static_cast<float>(period), period, seed + i * 17);
        norm += amp;
        amp *= 0.5f;
        period *= 2;
    }
    return total / norm;
}

inline float WrapAngle(float radians)
{
    constexpr float kTwoPi = 6.28318530718f;
    radians = std::fmod(radians + 3.14159265359f, kTwoPi);
    if (radians < 0.0f)
    {
        radians += kTwoPi;
    }
    return radians - 3.14159265359f;
}
} // namespace bb::math
