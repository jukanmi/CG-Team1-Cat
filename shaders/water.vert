// 강 정점 셰이더: 월드 위치와 클립 좌표(반사 텍스처 샘플링용) 전달
#version 330 core

layout(location = 0) in vec4 vPosition;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 fragPos;
out vec4 clipPos;

void main()
{
    vec4 worldPos = model * vPosition;
    fragPos = worldPos.xyz;
    clipPos = projection * view * worldPos;
    gl_Position = clipPos;
}
