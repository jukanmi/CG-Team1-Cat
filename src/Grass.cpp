// [역할] Grass: 절차적 생성으로 위치, 회전, 높이와 구부러진 정도가 랜덤한 풀잎을 격자에 맞춰 생성한다

#include "Grass.h"
#include <random>
#include <cstddef>
#include "Scene.h"

// Grass.h 선언의 구현

// random(float left, float right): left ~ right 사이의 난수 생성
// GrassParam의 seed를 시드값으로 한 rng 사용
static float random(std::mt19937& rng, float left, float right)
{
	return std::uniform_real_distribution<float>(left, right)(rng);
}

// generate(): params의 정보를 기반으로 기본 풀잎 메쉬와 인스턴스 데이터 생성 후 vao/vbo에 올림
bool Grass::generate(const GrassParams& params)
{
	if (!shader.initShader("shaders/grass.vert", "shaders/grass.frag"))
		return false;

	// planeWidth * planeDepth 크기 풀밭에 풀 bladeCount만큼 심을 때 격자 개수
	int cols = (int)glm::ceil(glm::sqrt(params.bladeCount * (float)params.planeWidth / params.planeDepth));
	int rows = (int)glm::ceil((float)params.bladeCount / cols);

	int actualBladeNum = cols * rows;

	// 초기화
	std::mt19937 rng(params.seed);
	instances.clear();
	instances.reserve(actualBladeNum);

	// 격자 하나 크기
	float cellX = params.planeWidth / cols;
	float cellZ = params.planeDepth / rows;

	bladeBaseWidth = params.bladeBaseWidth;

	// 풀잎메쉬 하나 만들기
	buildBasicBlade(params.segments);

	// 풀잎 인스턴스 rows * cols ~= bladeCount만큼 만들기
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

			// >> 풀잎 정보 저장하기
			instances.push_back({ glm::vec3(x, 0.0f, z), theta, h, lean });
		}
	}

	// 만들어진 메쉬랑 인스턴스 적용하기
	initInstancing();

	return true;
}

// buildBasicBlade(): 2차베지에곡선 중심으로 왼쪽/오른쪽으로 확장된 풀잎 1개의 메쉬를 만듦
// 실제 베지에곡선 계산은 셰이더에서 하고 여기서는 왼쪽과 오른쪽 정점의 정보만을 저장
// segments: 디테일레벨, 베지에곡선에서 몇개의 C(t)를 구할건지
void Grass::buildBasicBlade(int segments)
{
	// 초기화
	basicVertices.clear();
	basicIndices.clear();

	float segmentLength = 1.0f / segments;

	// segments만큼 정점 정보 만들어서 저장하기
	for (int i = 0; i <= segments; i++)
	{
		float t = segmentLength * i;

		// 왼쪽 정점
		basicVertices.push_back(glm::vec2(0.0f, t));

		// 오른쪽 정점
		basicVertices.push_back(glm::vec2(1.0f, t));
	}

	// indices 정점 채우기
	for (int s = 0; s < segments; s++)
	{
		unsigned int a = 2 * s;
		unsigned int b = a + 1;
		unsigned int c = a + 2;
		unsigned int d = a + 3;
		basicIndices.insert(basicIndices.end(), { a, b, d, d, c, a });
	}
}

// initInstancing(): 풀잎용 vao, vbo, instanceVBO, ebo 바인딩
void Grass::initInstancing()
{
	// 생성
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glGenBuffers(1, &instanceVBO);
	glGenBuffers(1, &ebo);

	// vao 바인드
	glBindVertexArray(vao);

	// 기본 풀잎 하나 정보
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, basicVertices.size() * sizeof(glm::vec2), basicVertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), 0);
	glEnableVertexAttribArray(0);

	// 인스턴스 데이터
	glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
	glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(GrassInstance), instances.data(), GL_STATIC_DRAW);

	//location 1
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void *)offsetof(GrassInstance, pos));
	glEnableVertexAttribArray(1);
	glVertexAttribDivisor(1, 1);

	// location 2
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)offsetof(GrassInstance, h));
	glEnableVertexAttribArray(2);
	glVertexAttribDivisor(2, 1);

	// 인덱스 정보
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, basicIndices.size() * sizeof(unsigned int), basicIndices.data(), GL_STATIC_DRAW);

	// 언바인드
	glBindVertexArray(0);

	indexCount = (int)basicIndices.size();
	instanceCount = (int)instances.size();
}

// draw(): 풀 전용 셰이더에 카메라, 조명, 그림자 uniform 넘기고 인스턴싱으로 한번에 그림
void Grass::draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3 viewPos,
	const glm::mat4& lightSpaceMatrix, const DirLight& light, float time)
{
	shader.use();
	shader.setMat4("view", view);
	shader.setMat4("projection", projection);
	shader.setVec3("viewPos", viewPos);
	shader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
	shader.setVec3("lightDir", light.dir);
	shader.setVec3("lightColor", light.color);
	shader.setFloat("lightIntensity", light.intensity);
	shader.setInt("lightOn", light.on);
	shader.setInt("shadowOn", light.shadow);
	shader.setInt("shadowMap", 1);
	shader.setVec3("segColor", glm::vec3(0.35f, 0.55f, 0.25f));
	shader.setFloat("bladeBaseWidth", bladeBaseWidth);
	shader.setFloat("time", time);
	glBindVertexArray(vao);
	glDrawElementsInstanced(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0, instanceCount);
	glBindVertexArray(0);
}
