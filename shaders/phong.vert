// Phong 정점 셰이더
// - 입력: layout(location=0) vec4 vPosition, 1 vec3 vNormal, 2 vec2 vTexCoord
// - uniform: model, view, projection, (섀도용) lightSpaceMatrix
// - 출력: 월드 위치, 월드 법선(transpose(inverse(mat3(model)))), UV, 광원 공간 위치
#version 330 core

layout(location = 0) in vec4 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;

out vec3 fragPos;    // 월드 위치
out vec3 fragNormal; // 월드 법선
out vec2 uv;
out vec4 fragPosLight;

void main()
{
    vec4 worldPos = model * vPosition;
    fragPos = worldPos.xyz;
    fragNormal = transpose(inverse(mat3(model))) * vNormal;
    uv = vTexCoord;
    fragPosLight = lightSpaceMatrix * worldPos;
    gl_Position = projection * view * worldPos;
}
