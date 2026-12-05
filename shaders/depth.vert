// 섀도 맵 깊이 패스 정점 셰이더
// - gl_Position = lightSpaceMatrix * model * vPosition
#version 330 core

layout(location = 0) in vec4 vPosition;

uniform mat4 model;
uniform mat4 lightSpaceMatrix;

void main()
{
    gl_Position = lightSpaceMatrix * model * vPosition;
}
