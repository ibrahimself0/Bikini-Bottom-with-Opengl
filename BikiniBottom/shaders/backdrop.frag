#version 330 core

in vec2 vUV;

uniform vec3 uCameraPosition;
uniform vec3 uFogColor;
uniform sampler2D uCaustics;
uniform float uWaterSurfaceY;
uniform float uTime;
uniform float uCausticsStrength;

out vec4 FragColor;

void main()
{
    float depth = clamp((uWaterSurfaceY - uCameraPosition.y) / (uWaterSurfaceY + 18.0), 0.0, 1.0);
    vec3 shallowTop = vec3(0.18, 0.68, 0.84);
    vec3 shallowBottom = vec3(0.04, 0.30, 0.52);
    vec3 deepTop = vec3(0.04, 0.24, 0.44);
    vec3 deepBottom = vec3(0.008, 0.045, 0.13);

    vec3 top = mix(shallowTop, deepTop, depth);
    vec3 bottom = mix(shallowBottom, deepBottom, depth);
    vec3 color = mix(bottom, top, pow(vUV.y, 0.85));

    // Soft sun glow filtering down from the surface.
    vec2 glowCenter = vec2(0.5 + 0.08 * sin(uTime * 0.1), 1.05);
    float glow = exp(-dot((vUV - glowCenter) * vec2(1.4, 1.0),
                          (vUV - glowCenter) * vec2(1.4, 1.0)) * 5.0);
    color += vec3(0.18, 0.34, 0.36) * glow * (1.0 - 0.6 * depth);

    // Faint caustic veil in the upper part of the view.
    if (uCausticsStrength > 0.001 && vUV.y > 0.55)
    {
        float veil = texture(uCaustics, vUV * vec2(1.6, 0.9) + vec2(uTime * 0.015, uTime * 0.01)).r;
        color += vec3(0.05, 0.13, 0.15) * veil * (vUV.y - 0.55) * uCausticsStrength;
    }
    color = mix(color, uFogColor, 0.18);
    FragColor = vec4(color, 1.0);
}
