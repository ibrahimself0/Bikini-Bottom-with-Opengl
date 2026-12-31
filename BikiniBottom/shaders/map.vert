#version 330 core

layout (location = 0) in vec3 aPos;

uniform float uAspect;

out vec2 vUV;

void main()
{
    // Flip V so north (-Z, row 0 of map.png) appears at the top of the HUD.
    vUV = vec2(aPos.x, 1.0 - aPos.y);
    // Square HUD map pinned to the top-right corner, sized by viewport height.
    float h = 0.42;
    float w = h / uAspect;
    vec2 origin = vec2(0.96 - w, 0.96 - h);
    gl_Position = vec4(origin + aPos.xy * vec2(w, h), 0.0, 1.0);
}
