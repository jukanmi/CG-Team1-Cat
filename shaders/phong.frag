// Phong / Blinn-Phong 프래그먼트 셰이더
// - 방향광: lightDir, lightColor, lightIntensity, lightOn
// - 재질: useTexture ? texture(tex, uv) : segColor (Kd), 스펙큘러, shininess
// - 섀도: shadowMap 샘플링 + bias, PCF (TODO)
// - 선택 하이라이트: highlight uniform이면 색 덧입히기
#version 330 core

in vec3 fragPos;
in vec3 fragNormal;
in vec2 uv;

out vec4 fragColor;

uniform vec3 lightDir;       // 빛이 향하는 방향
uniform vec3 lightColor;
uniform float lightIntensity;
uniform int lightOn;
uniform vec3 viewPos;        // 카메라 월드 위치 (스펙큘러용)

uniform vec3 segColor;       // Kd
uniform int useTexture;
uniform sampler2D tex;
uniform int highlight;

const float ambient = 0.25;
const float specStrength = 0.3;
const float shininess = 32.0;

void main()
{
    vec3 kd = (useTexture != 0) ? texture(tex, uv).rgb : segColor;
    vec3 color = ambient * kd;

    if (lightOn != 0) {
        vec3 N = normalize(fragNormal);
        vec3 L = normalize(-lightDir);
        vec3 V = normalize(viewPos - fragPos);
        vec3 H = normalize(L + V);

        float diff = max(dot(N, L), 0.0);
        float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), shininess) : 0.0;
        color += lightIntensity * lightColor * (diff * kd + specStrength * spec);
    }

    if (highlight != 0)
        color = mix(color, vec3(1.0, 0.85, 0.2), 0.35);

    fragColor = vec4(color, 1.0);
}
