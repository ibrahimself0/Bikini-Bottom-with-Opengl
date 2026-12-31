#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in vec2 vTexCoord;

uniform sampler2D tex0;
uniform sampler2D uCaustics;
uniform int uHasTexture;

uniform vec3 uMaterialColor;
uniform float uAlpha;
uniform float uShininess;
uniform float uReflectivity;
uniform vec3 uEmissive;
uniform float uReceivesCaustics;

uniform bool uLighting;
uniform vec3 uCameraPosition;
uniform vec3 uLightDir;
uniform vec3 uSunColor;
uniform vec3 uAmbientColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uCausticsStrength;
uniform float uWaterSurfaceY;
uniform float uTime;

uniform int uPointLightCount;
uniform vec3 uPointPos[24];
uniform vec3 uPointColor[24];
uniform float uPointRange[24];

out vec4 FragColor;

void main()
{
    vec3 base = vColor * uMaterialColor;
    if (uHasTexture == 1)
    {
        base *= texture(tex0, vTexCoord).rgb;
    }

    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing)
    {
        N = -N;
    }
    vec3 V = normalize(uCameraPosition - vWorldPos);

    if (!uLighting)
    {
        FragColor = vec4(base + uEmissive, uAlpha);
        return;
    }

    // Sunlight filtered through the water column.
    float sunDiffuse = max(dot(N, uLightDir), 0.0);
    vec3 sunHalf = normalize(uLightDir + V);
    float sunSpec = pow(max(dot(N, sunHalf), 0.0), max(uShininess, 1.0)) * step(0.0, sunDiffuse);
    vec3 lit = uAmbientColor * base
             + uSunColor * (base * sunDiffuse + vec3(0.35) * sunSpec);

    // Local point lamps installed by the zones.
    for (int i = 0; i < uPointLightCount && i < 24; ++i)
    {
        vec3 toLight = uPointPos[i] - vWorldPos;
        float dist = length(toLight);
        if (dist >= uPointRange[i] || dist < 0.0001)
        {
            continue;
        }
        vec3 L = toLight / dist;
        float attenuation = pow(clamp(1.0 - dist / uPointRange[i], 0.0, 1.0), 2.0);
        float diffuse = max(dot(N, L), 0.0);
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), max(uShininess, 1.0)) * step(0.0, diffuse);
        lit += uPointColor[i] * attenuation * (base * diffuse + vec3(0.28) * spec);
    }

    // Two drifting layers of animated caustic light on upward-facing surfaces.
    if (uReceivesCaustics > 0.5 && uCausticsStrength > 0.001)
    {
        vec2 uv1 = vWorldPos.xz * 0.045 + vec2(uTime * 0.020, uTime * 0.013);
        vec2 uv2 = vWorldPos.xz * 0.075 - vec2(uTime * 0.015, uTime * 0.026);
        float caustic = texture(uCaustics, uv1).r * 0.65 + texture(uCaustics, uv2).r * 0.45;
        float depthFade = clamp((vWorldPos.y + 18.0) / (uWaterSurfaceY + 18.0), 0.0, 1.0);
        lit += vec3(0.32, 0.72, 0.78) * caustic * max(N.y, 0.0)
             * uCausticsStrength * depthFade * (0.35 + 0.65 * sunDiffuse);
    }

    // Fresnel sky reflection for glass windows, mirrors and wet surfaces.
    if (uReflectivity > 0.001)
    {
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.5);
        vec3 skyTint = mix(vec3(0.05, 0.28, 0.48), vec3(0.55, 0.92, 0.98),
                           clamp((vWorldPos.y + 8.0) / (uWaterSurfaceY + 8.0), 0.0, 1.0));
        lit = mix(lit, skyTint + vec3(0.35) * sunSpec, clamp(fresnel * uReflectivity * 1.5, 0.0, 0.9));
    }

    lit += uEmissive;

    // Underwater distance and depth fog toward the ambient water color.
    float distanceToCamera = length(uCameraPosition - vWorldPos);
    float fogFactor = smoothstep(uFogStart, uFogEnd, distanceToCamera);
    float depth = clamp((uWaterSurfaceY - vWorldPos.y) / (uWaterSurfaceY + 18.0), 0.0, 1.0);
    vec3 fog = uFogColor * mix(1.12, 0.68, depth);
    FragColor = vec4(mix(lit, fog, fogFactor), uAlpha);
}
