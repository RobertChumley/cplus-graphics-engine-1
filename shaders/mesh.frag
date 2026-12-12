#version 450 core

in vec3 WorldPosition;
in vec3 WorldNormal;

out vec4 FragColor;

uniform vec3 uObjectColor;
uniform vec3 uLightPosition;
uniform vec3 uLightColor;
uniform vec3 uCameraPosition;

void main()
{
    vec3 normal = normalize(WorldNormal);

    vec3 lightDirection =
    normalize(uLightPosition - WorldPosition);

    vec3 viewDirection =
    normalize(uCameraPosition - WorldPosition);

    vec3 halfwayDirection =
    normalize(lightDirection + viewDirection);

    float diffuse = max(
            dot(normal, lightDirection),
            0.0
    );

    float specular = 0.0;

    if (diffuse > 0.0) {
        specular = pow(
                max(dot(normal, halfwayDirection), 0.0),
                32.0
        );
    }

    vec3 ambient =
    0.15 * uObjectColor;

    vec3 lighting =
    ambient +
    diffuse * uLightColor * uObjectColor +
    0.4 * specular * uLightColor;

    FragColor = vec4(lighting, 1.0);
}