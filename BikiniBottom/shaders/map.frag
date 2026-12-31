#version 330 core

in vec2 vUV;

uniform sampler2D uMap;
uniform vec2 uPlayerUV;
uniform float uHeading;      // radians, 0 = north (-Z)
uniform int uActiveSector;   // -1 = open sea, 0..4 = zone index
uniform vec2 uSectorCenters[5];
uniform float uSectorRadii[5];
uniform float uTime;

out vec4 FragColor;

void main()
{
    vec3 color = texture(uMap, vUV).rgb;

    // Highlight the sector the viewer is currently standing in.
    for (int i = 0; i < 5; ++i)
    {
        if (i == uActiveSector)
        {
            float d = length(vUV - uSectorCenters[i]);
            float r = uSectorRadii[i];
            float pulse = 0.65 + 0.35 * sin(uTime * 4.0);
            float ring = smoothstep(r - 0.010, r - 0.003, d)
                       * (1.0 - smoothstep(r, r + 0.008, d));
            color += vec3(1.0, 0.95, 0.35) * ring * pulse;
        }
    }

    // Viewer arrow (map UV: +U east, +V south, so north is -V).
    vec2 delta = vUV - uPlayerUV;
    vec2 fwd = vec2(sin(uHeading), -cos(uHeading));
    vec2 right = vec2(fwd.y, -fwd.x);
    float along = dot(delta, fwd);
    float side = dot(delta, right);
    float outline = step(-0.010, along) * step(along, 0.026)
                  * step(abs(side), max(0.0, (0.026 - along) * 0.68));
    float arrow = step(-0.007, along) * step(along, 0.022)
                * step(abs(side), max(0.0, (0.022 - along) * 0.60));
    color = mix(color, vec3(0.02, 0.08, 0.14), outline * 0.9);
    color = mix(color, vec3(1.0, 1.0, 1.0), arrow);

    // Frame
    float border = step(vUV.x, 0.006) + step(0.994, vUV.x)
                 + step(vUV.y, 0.006) + step(0.994, vUV.y);
    color = mix(color, vec3(0.72, 0.94, 1.0), clamp(border, 0.0, 1.0) * 0.85);

    FragColor = vec4(color, 0.92);
}
