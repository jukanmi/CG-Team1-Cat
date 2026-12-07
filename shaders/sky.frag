#version 330 core

in vec2 ndc;
out vec4 fragColor;

uniform mat4 invViewProj;
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform float lightIntensity;
uniform int lightOn;
uniform vec3 horizonColor;
uniform vec3 zenithColor;

void main()
{
    vec4 w = invViewProj * vec4(ndc, 1.0, 1.0);
    vec3 d = normalize(w.xyz / w.w);
    vec3 toSun = normalize(-lightDir);
    float c = (lightOn != 0) ? max(dot(d, toSun), 0.0) : 0.0;

    vec3 hz = mix(horizonColor, lightColor, 0.35 * pow(c, 4.0));
    vec3 col = mix(hz, zenithColor, sqrt(clamp(d.y, 0.0, 1.0)));
    col = mix(col, hz * 0.75, clamp(-d.y * 6.0, 0.0, 1.0));

    if (lightOn != 0) {
        col += lightColor * lightIntensity * (0.18 * pow(c, 24.0) + 0.35 * pow(c, 600.0));
        col = mix(col, vec3(1.0, 0.97, 0.9), smoothstep(cos(radians(2.0)), cos(radians(1.6)), c));
    }
    fragColor = vec4(col, 1.0);
}
