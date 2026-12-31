#pragma once

#include <glm/glm.hpp>

#include <string>

namespace bb
{
// Surface appearance shared by every manually modelled object.
struct Material
{
    glm::vec3 color{ 1.0f, 1.0f, 1.0f };
    std::string texture;             // key in TextureManager; empty = untextured
    float alpha = 1.0f;              // < 1 routes to the transparent pass
    float shininess = 28.0f;         // Blinn-Phong exponent
    float reflectivity = 0.0f;       // Fresnel sky/water reflection strength (glass / mirrors)
    glm::vec3 emissive{ 0.0f };      // self-lit contribution (lamps, signs)
    bool twoSided = false;
    bool receivesCaustics = true;

    bool IsTransparent() const { return alpha < 0.999f; }
};

namespace materials
{
inline Material Sand()      { return { { 1.0f, 0.96f, 0.85f }, "sand", 1.0f, 12.0f, 0.0f, glm::vec3(0.0f), false, true }; }
inline Material Rock()      { return { { 0.92f, 0.96f, 1.0f }, "rock", 1.0f, 24.0f, 0.02f, glm::vec3(0.0f), false, true }; }
inline Material Trench()    { return { { 0.85f, 0.85f, 1.0f }, "trench", 1.0f, 16.0f, 0.0f, glm::vec3(0.0f), false, false }; }
inline Material Glass()     { return { { 0.80f, 0.96f, 1.0f }, "glass", 0.38f, 96.0f, 0.65f, { 0.02f, 0.05f, 0.07f }, true, false }; }
inline Material Mirror()    { return { { 0.90f, 0.96f, 1.0f }, "", 1.0f, 128.0f, 0.92f, glm::vec3(0.02f), false, false }; }
inline Material Wood()      { return { { 1.0f, 1.0f, 1.0f }, "wood", 1.0f, 20.0f, 0.04f, glm::vec3(0.0f), false, true }; }
inline Material Metal()     { return { { 1.0f, 1.0f, 1.0f }, "metal", 1.0f, 64.0f, 0.25f, glm::vec3(0.0f), false, true }; }
inline Material Coral()     { return { { 1.0f, 1.0f, 1.0f }, "coral", 1.0f, 18.0f, 0.0f, glm::vec3(0.0f), false, true }; }
inline Material Seaweed()   { return { { 1.0f, 1.0f, 1.0f }, "seaweed", 1.0f, 14.0f, 0.0f, glm::vec3(0.0f), true, true }; }
inline Material Road()      { return { { 1.0f, 1.0f, 1.0f }, "tile", 1.0f, 32.0f, 0.06f, glm::vec3(0.0f), false, true }; }
inline Material Bubble()    { return { { 0.85f, 0.97f, 1.0f }, "bubble", 0.65f, 80.0f, 0.55f, glm::vec3(0.05f), true, false }; }
inline Material Flat(const glm::vec3& color, float shininess = 24.0f, float reflectivity = 0.0f)
{
    return { color, "", 1.0f, shininess, reflectivity, glm::vec3(0.0f), false, true };
}
inline Material Glow(const glm::vec3& color, float intensity = 1.0f)
{
    return { color, "", 1.0f, 32.0f, 0.0f, color * intensity, false, false };
}
} // namespace materials
} // namespace bb
