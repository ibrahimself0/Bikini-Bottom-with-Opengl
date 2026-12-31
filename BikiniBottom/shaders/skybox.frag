#version 330 core

in vec3 vDirection;

uniform samplerCube uSkybox;
uniform vec3 uFogColor;
uniform float uDepth;  // 0.0 near the surface, 1.0 in the deep trenches
uniform float uTime;

out vec4 FragColor;

void main()
{
    vec3 sky = texture(uSkybox, normalize(vDirection)).rgb;

    // Underwater color grading: turquoise near the surface, indigo in the abyss.
    vec3 tint = mix(vec3(0.72, 0.96, 1.00), vec3(0.28, 0.52, 0.82), uDepth);
    float visibility = mix(0.90, 0.45, uDepth);
    vec3 graded = sky * tint;

    // Gentle drifting caustic shimmer on the distant backdrop.
    float shimmer = 0.03 * (0.5 + 0.5 * sin(vDirection.x * 9.0 + uTime * 0.6)
                                  * cos(vDirection.z * 7.0 - uTime * 0.4));
    graded += vec3(0.10, 0.30, 0.34) * shimmer * (1.0 - uDepth);

    FragColor = vec4(mix(uFogColor, graded, visibility), 1.0);
}
