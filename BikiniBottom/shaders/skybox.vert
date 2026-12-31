#version 330 core

layout (location = 0) in vec3 aPos;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vDirection;

void main()
{
    // Cubemap direction is the world-space ray from the camera; strip translation
    // so the cube is always centered on the viewer.
    vDirection = aPos;
    gl_Position = uProjection * mat4(mat3(uView)) * vec4(aPos, 1.0);
}
