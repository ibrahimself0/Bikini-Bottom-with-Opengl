#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;
in vec2 vTexCoord;

uniform sampler2D tex0;
uniform vec3 uCameraPosition;
uniform vec3 uLightPosition;
uniform vec3 uLightColor;
uniform bool uLighting;

out vec4 FragColor;

void main()
{
    vec3 baseColor = vColor;

    // Subtle procedural checker so the UV attribute is visibly used.
    float checker = mod(floor(vTexCoord.x * 4.0) + floor(vTexCoord.y * 4.0), 2.0);
    baseColor *= mix(0.92, 1.0, checker);

    if (!uLighting)
    {
        FragColor = vec4(baseColor, 1.0);
        return;
    }

    vec3 normal = normalize(vNormal);
    if (!gl_FrontFacing)
    {
        normal = -normal;
    }

    vec3 lightDirection = normalize(uLightPosition - vWorldPosition);
    vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
    vec3 halfVector = normalize(lightDirection + viewDirection);

    float diffuse = max(dot(normal, lightDirection), 0.0);
    float specular = pow(max(dot(normal, halfVector), 0.0), 32.0) * step(0.0, diffuse);

    vec3 ambient = vec3(0.18, 0.20, 0.24) * baseColor;
    vec3 litColor = ambient + uLightColor * (diffuse * baseColor + specular * 0.4);

    FragColor = vec4(litColor, 1.0);
}
