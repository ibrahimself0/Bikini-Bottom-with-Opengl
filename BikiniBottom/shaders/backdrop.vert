#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTexCoord;

out vec2 vUV;

void main()
{
    vUV = aTexCoord;
    gl_Position = vec4(aPos.xy, 0.9999, 1.0);
}
