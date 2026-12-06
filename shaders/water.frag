// 강 프래그먼트 셰이더: 물색 + 반사 텍스처(동물) * 프레넬 + 방향광 스펙큘러
#version 330 core

in vec3 fragPos;
in vec4 clipPos;
out vec4 fragColor;

uniform sampler2D reflTex;
uniform vec3 segColor;       // 물색
uniform vec3 viewPos;
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform float lightIntensity;
uniform int lightOn;

void main()
{
    vec3 V = normalize(viewPos - fragPos);
    float fres = 0.35 + 0.65 * pow(1.0 - max(V.y, 0.0), 3.0); // 비스듬히 볼수록 반사 강해짐

    vec2 suv = clipPos.xy / clipPos.w * 0.5 + 0.5;
    vec4 refl = texture(reflTex, suv);
    vec3 color = mix(segColor, refl.rgb, fres * refl.a);

    if (lightOn != 0) {
        vec3 H = normalize(normalize(-lightDir) + V);
        color += lightIntensity * lightColor * 2.0 * pow(max(H.y, 0.0), 256.0);
    }
    fragColor = vec4(color, 1.0);
}
