#version 450 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

out vec3 WorldPosition;
out vec3 WorldNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

void main()
{
    vec4 worldPosition =
    uModel * vec4(aPosition, 1.0);

    WorldPosition = worldPosition.xyz;

    WorldNormal =
    mat3(transpose(inverse(uModel))) * aNormal;

    gl_Position =
    uProjection *
    uView *
    worldPosition;
}