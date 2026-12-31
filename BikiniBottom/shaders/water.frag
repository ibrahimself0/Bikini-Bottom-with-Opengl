#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uCaustics;
uniform vec3 uCameraPosition;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uTime;

out vec4 FragColor;

void main()
{
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPosition - vWorldPos);
    float fresnel = pow(1.0 - abs(dot(N, V)), 2.2);

    vec2 uv1 = vWorldPos.xz * 0.055 + vec2(uTime * 0.025, -uTime * 0.018);
    vec2 uv2 = vWorldPos.xz * 0.032 - vec2(uTime * 0.012, uTime * 0.021);
    float shimmer = texture(uCaustics, uv1).r * 0.6 + texture(uCaustics, uv2).r * 0.5;

    vec3 deepWater = vec3(0.08, 0.42, 0.62);
    vec3 brightSurface = vec3(0.58, 0.94, 1.00);
    vec3 color = mix(deepWater, brightSurface, clamp(shimmer * 0.7 + fresnel * 0.5, 0.0, 1.0));

    float distanceToCamera = length(uCameraPosition - vWorldPos);
    float fogFactor = smoothstep(uFogStart, uFogEnd, distanceToCamera);
    color = mix(color, uFogColor * 1.3, fogFactor);

    float alpha = clamp(0.22 + 0.28 * shimmer + 0.25 * fresnel, 0.18, 0.72);
    FragColor = vec4(color, alpha);
}
