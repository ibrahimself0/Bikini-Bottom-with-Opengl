#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform float uTime;

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vTexCoord;

void main()
{
    vec3 pos = aPos;
    pos.y += 0.45 * sin(pos.x * 0.12 + uTime * 1.3) * cos(pos.z * 0.10 + uTime * 0.9);
    pos.y += 0.22 * sin((pos.x + pos.z) * 0.24 - uTime * 1.8);

    float dx = 0.45 * 0.12 * cos(pos.x * 0.12 + uTime * 1.3) * cos(pos.z * 0.10 + uTime * 0.9)
             + 0.22 * 0.24 * cos((pos.x + pos.z) * 0.24 - uTime * 1.8);
    float dz = -0.45 * 0.10 * sin(pos.x * 0.12 + uTime * 1.3) * sin(pos.z * 0.10 + uTime * 0.9)
             + 0.22 * 0.24 * cos((pos.x + pos.z) * 0.24 - uTime * 1.8);

    vec4 worldPos = uModel * vec4(pos, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = normalize(transpose(inverse(mat3(uModel))) * normalize(vec3(-dx, 1.0, -dz)));
    vTexCoord = aTexCoord;
    gl_Position = uProjection * uView * worldPos;
}
