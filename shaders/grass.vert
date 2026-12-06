// 풀잎 인스턴싱 정점 셰이더
// - 인스턴스 속성: 위치/회전/크기 (instance VBO, glVertexAttribDivisor)
// - time uniform으로 풀잎 끝 흔들기 (높이에 비례)

#version 330 core

layout(location = 0) in vec2 aBlade; // (u, t) 기본 풀잎 정점
layout(location = 1) in vec4 aInstance; // (pos.x, pos.y, pos.z, angle) 각 풀잎 인스턴스 정보
layout(location = 2) in vec2 aShape; // (h, lean) 각 풀잎 인스턴스 정보

// model은 인스턴스 데이터(location 1)로 만듦
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;
uniform float bladeBaseWidth;
uniform float time;
uniform float windSpeed;
uniform float windStrength;
uniform float windWaveLength;
uniform float windAngle;

out vec3 fragPos; // 월드 위치
out vec3 fragNormal; // 월드 법선
out vec2 uv;
out vec4 fragPosLight;

void main()
{
	float u = aBlade.x, t = aBlade.y;
	float h = aShape.x, lean = aShape.y;

	// p0 ~ p2: 2차 베지에곡선 컨트롤포인트 밑둥 ~ 풀잎끝
	vec3 p0 = vec3(0.0, 0.0, 0.0);
	vec3 p1 = vec3(0.0, h * 0.7, lean * 0.2);
	vec3 p2 = vec3(0.0, h * 0.95, lean);
	vec3 side = vec3(1.0, 0.0, 0.0);

	// t = 0 ~ 1일 때 위치와 접선 구하기
	vec3 center = (1.0 - 2.0 * t + t * t) * p0 + (2.0 * t - 2.0 * t * t) * p1 + t * t * p2;
	vec3 tangent = (2.0 - 2.0 * t) * (p1 - p0) + 2.0 * t * (p2 - p1);

	// 접선과 폭 방향 측면의 외적으로 법선 구하기
	vec3 localNormal = normalize(cross(side, normalize(tangent)));
	localNormal = normalize(mix(localNormal, vec3(0.0, 1.0, 0.0), 0.5));

	// t = 0 ~ 1일 때 풀잎 폭 구하기
	float width = bladeBaseWidth * (1.0 - t);


	// 중심에서 +- side * 0.5 * width만큼 떨어진 좌우 로컬위치
	// 왼쪽이면 -, 오른쪽이면 +
	vec3 localPos = center + side * (u - 0.5) * width;

	// 풀잎 월드 위치와 회전
	vec3 rootPos = aInstance.xyz;
	float angle = aInstance[3];

	mat3 rotation =
	mat3(cos(angle), 0.0, -sin(angle),
	0.0, 1.0, 0.0,
	sin(angle), 0.0, cos(angle));

	fragPos = rotation * localPos + rootPos;
	fragNormal = rotation * localNormal;

	// 바람 처리
	vec3 windDir = vec3(cos(windAngle), 0.0, sin(windAngle));
	float waveK = 2.0 * radians(180.0) / windWaveLength;
	float phase = -dot(rootPos.xz, windDir.xz) * waveK + angle * 0.15;
	fragPos += windDir * (0.6 + 0.4 * sin(time * windSpeed + phase)) * windStrength * t * t * h;

	uv = vec2(u, t);
	fragPosLight = lightSpaceMatrix * vec4(fragPos, 1.0);
	gl_Position = projection * view * vec4(fragPos, 1.0);
}
