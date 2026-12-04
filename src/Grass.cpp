// [역할] Grass: 절차적 생성으로 위치, 회전, 높이와 구부러진 정도가 랜덤한 풀잎을 격자에 맞춰 생성한다

#include "Grass.h"
#include <random>

// Grass.h 선언의 구현

static float random(std::mt19937& rng, float left, float right)
{
	return std::uniform_real_distribution<float>(left, right)(rng);
}

bool Grass::generate(const GrassParams& params)
{
	// planeWidth * planeDepth 크기 풀밭에 풀 bladeCount만큼 심을 때 격자 개수
	int cols = (int)glm::ceil(glm::sqrt(params.bladeCount * (float)params.planeWidth / params.planeDepth));
	int rows = (int)glm::ceil((float)params.bladeCount / cols);

	int actualBladeNum = cols * rows;

	// 초기화
	std::mt19937 rng(params.seed);
	mesh.vertices.clear();
	mesh.vertices.reserve(actualBladeNum * (params.segments + 1) * 2);
	mesh.normals.clear();
	mesh.normals.reserve(actualBladeNum * (params.segments + 1) * 2);
	mesh.texCoords.clear();
	mesh.texCoords.reserve(actualBladeNum * (params.segments + 1) * 2);
	mesh.indices.clear();
	mesh.indices.reserve(actualBladeNum * params.segments * 6);

	// 격자 하나 크기
	float cellX = params.planeWidth / cols;
	float cellZ = params.planeDepth / rows;

	// 풀잎 rows * cols ~= bladeCount만큼 만들기
	for (int r = 0; r < rows; r++)
	{
		for (int c = 0; c < cols; c++)
		{
			// minH ~ maxH 사이로 풀잎 높이
			float h = random(rng, params.minH, params.maxH);
			// 0 ~ h * maxLean 사이로 휘는 정도 정하기
			float lean = random(rng, 0.0f, h * params.maxLean);

			// 격자 안에서 위치 랜덤
			float x = -params.planeWidth / 2.0f + (c + 0.5f) * cellX + random(rng, -cellX / 2.0f, cellX / 2.0f);
			float z = -params.planeDepth / 2.0f + (r + 0.5f) * cellZ + random(rng, -cellZ / 2.0f, cellZ / 2.0f);

			// 회전각도 랜덤
			float theta = random(rng, 0.0f, glm::two_pi<float>());

			// 위치 * 회전 적용
			glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, z))
				* glm::rotate(glm::mat4(1.0f), theta, glm::vec3(0.0f, 1.0f, 0.0f));

			// 풀잎만들기
			addBlade(model, params.bladeBaseWidth, h, lean, params.segments);
		}
	}
	mesh.initGL();
	mesh.segColor = glm::vec3(0.35f, 0.55f, 0.25f);
	return true;
}

void Grass::addBlade(const glm::mat4& model, float baseWidth, float h, float lean, int segments)
{
	unsigned int base = (unsigned int)mesh.vertices.size();

	float segmentLength = 1.0f / segments;

	// p0 ~ p2: 2차 베지에곡선 컨트롤포인트 밑둥 ~ 풀잎끝
	glm::vec3 p0 = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::vec3 p1 = glm::vec3(0.0f, h * 0.7f, lean * 0.2f);
	glm::vec3 p2 = glm::vec3(0.0f, h * 0.95f, lean);
	glm::vec3 side = glm::vec3(1.0f, 0.0f, 0.0f);

	// 중간점 C(t)를 segments개 만큼 만들기
	for (int i = 0; i <= segments; i++)
	{
		float t1 = segmentLength * i;
		float t2 = t1 * t1;
		// t = 0 ~ 1일 때 위치와 접선 구하기
		glm::vec3 center = (1.0f - 2 * t1 + t2) * p0 + (2 * t1 - 2 * t2) * p1 + t2 * p2;
		glm::vec3 tangent = (2 - 2 * t1) * (p1 - p0) + 2 * t1 * (p2 - p1);

		// 접선과 폭 방향 측면의 외적으로 법선 구하기
		glm::vec3 normal = glm::normalize(glm::cross(side, glm::normalize(tangent)));
		normal = glm::normalize(glm::mix(normal, glm::vec3(0.0f, 1.0f, 0.0f), 0.5f));

		// t = 0 ~ 1일 때 풀잎 폭 구하기
		float w = baseWidth * (1.0f - t1);

		// 왼쪽 정점
		glm::vec3 left = center - side * w / 2.0f;
		mesh.vertices.push_back(model * glm::vec4(left, 1.0f));
		mesh.normals.push_back(glm::mat3(model) * normal);
		mesh.texCoords.push_back(glm::vec2(0.0f, t1));

		// 오른쪽 정점
		glm::vec3 right = center + side * w / 2.0f;
		mesh.vertices.push_back(model * glm::vec4(right, 1.0f));
		mesh.normals.push_back(glm::mat3(model) * normal);
		mesh.texCoords.push_back(glm::vec2(1.0f, t1));
	}

	for (int s = 0; s < segments; s++)
	{
		unsigned int a = base + 2 * s;
		unsigned int b = a + 1;
		unsigned int c = a + 2;
		unsigned int d = a + 3;
		mesh.indices.insert(mesh.indices.end(), { a, b, d, d, c, a });
	}
}

void Grass::draw(const ShaderProgram& shader)
{
	mesh.render(shader);
}
