// [역할] Grass: 절차적 생성으로 위치, 회전, 높이와 구부러진 정도가 랜덤한 풀잎을 격자에 맞춰 생성한다

#include "Grass.h"
#include <random>
#include <cstddef>
#include "Scene.h"
#include <algorithm>

// Grass.h 선언의 구현

// random(float left, float right): left ~ right 사이의 난수 생성
// GrassParam의 seed를 시드값으로 한 rng 사용
static float random(std::mt19937& rng, float left, float right)
{
	return std::uniform_real_distribution<float>(left, right)(rng);
}

// getPlanes(): frustumMatrix = projection * view에 대응하는 평면 6개를 구함
static void getPlanes(const glm::mat4& frustumMatrix, glm::vec4 planes[])
{
	glm::mat4 t = glm::transpose(frustumMatrix);
	planes[0] = t[3] + t[0];
	planes[1] = t[3] - t[0];
	planes[2] = t[3] + t[1];
	planes[3] = t[3] - t[1];
	planes[4] = t[3] + t[2];
	planes[5] = t[3] - t[2];
}

// canSeeAABB(): 시야 평면과 청크박스가 겹치는지 검사
static bool canSeeAABB(const glm::vec4 planes[], glm::vec3 min, glm::vec3 max)
{
	for (int i = 0; i < 6; i++)
	{
		glm::vec3 p;
		p.x = planes[i].x >= 0 ? max.x : min.x;
		p.y = planes[i].y >= 0 ? max.y : min.y;
		p.z = planes[i].z >= 0 ? max.z : min.z;
		// 
		if (glm::dot(glm::vec3(planes[i]), p) + planes[i].w < 0.0f)
			return false;
	}
	return true;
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
	int chunkCols = (int)glm::ceil(params.planeWidth / params.chunkSize);
	int chunkRows = (int)glm::ceil(params.planeDepth / params.chunkSize);
	int chunkNum = chunkRows * chunkCols;

	// 초기화
	std::mt19937 rng(params.seed);
	instances.clear();
	instances.reserve(actualBladeNum);
	chunks.clear();
	chunks.reserve(chunkNum);

	// 격자 하나 크기
	float cellX = params.planeWidth / cols;
	float cellZ = params.planeDepth / rows;

	// params에서 추후 쓸 값들 저장하기
	bladeBaseWidth = params.bladeBaseWidth;
	lodNear = params.lodNear;
	lodFar = params.lodFar;
	lodMinRatio = params.lodMinRatio;

	// 풀잎메쉬 하나 만들기
	buildBasicBlade(params.segments);

	// 청크번호대로 인스턴스 정렬하기 위한 임시 컨테이너
	// chunkInstances[청크번호]
	std::vector<std::vector<GrassInstance>> chunkInstances;
	chunkInstances.clear();
	chunkInstances.resize(chunkNum);
	for (int i = 0; i < chunkInstances.size(); i++)
	{
		chunkInstances[i].clear();
		chunkInstances[i].reserve(actualBladeNum / chunkNum);
	}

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

			if (glm::abs(x) < params.riverHalfWidth) continue; // 강 구간은 풀 없음

			// 회전각도 랜덤
			float theta = random(rng, 0.0f, glm::two_pi<float>());

			// 청크 번호에 따라 저장
			int cx = glm::clamp((int)((x + (float)params.planeWidth / 2.0f) / params.chunkSize), 0, chunkCols - 1);
			int cz = glm::clamp((int)((z + (float)params.planeDepth / 2.0f) / params.chunkSize), 0, chunkRows - 1);
			int chunkIndex = cz * chunkCols + cx;
			chunkInstances[chunkIndex].push_back({ glm::vec3(x, 0.0f, z), theta, h, lean });
		}
	}

	// 청크번호대로 정렬된 인스턴스 집어넣기
	float margin = params.maxH * params.maxLean + MAX_WIND_STRENGTH + bladeBaseWidth / 2.0f;
	for (int i = 0; i < chunkInstances.size(); i++)
	{
		int cx = i % chunkCols;
		int cz = i / chunkCols;
		float x0 = -params.planeWidth / 2.0f + cx * params.chunkSize;
		float x1 = x0 + params.chunkSize;
		float z0 = -params.planeDepth / 2.0f + cz * params.chunkSize;
		float z1 = z0 + params.chunkSize;

		// lod를 위해 청크 내부 셔플하기(일부만 그려도 청크 내부를 전체적으로 채울 수 있게)
		std::shuffle(chunkInstances[i].begin(), chunkInstances[i].end(), rng);

		chunks.push_back({ glm::vec3(x0 - margin, 0.0f, z0 - margin), glm::vec3(x1 + margin, params.maxH, z1 + margin),
			(int)instances.size(), (int)chunkInstances[i].size() });
		for (int j = 0; j < chunkInstances[i].size(); j++)
			instances.push_back(chunkInstances[i][j]);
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
	shader.setFloat("bladeBaseWidth", bladeBaseWidth);
	shader.setFloat("time", time);
	shader.setFloat("windAngle", windAngle);
	shader.setFloat("windSpeed", windSpeed);
	shader.setFloat("windWaveLength", windWaveLength);
	shader.setFloat("windStrength", windStrength);
	shader.setVec3("segColor", grassColor);
	
	// 시야 안쪽 청크만 그리기

	// projection * view frustum의 평면들 구하기
	glm::vec4 planes[6];
	getPlanes(projection * view, planes);
	
	glBindVertexArray(vao);

	glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

	drawChunks = drawBlades = 0;
	// 청크마다 그리기
	for (int i = 0; i < chunks.size(); i++)
	{
		// 청크에 풀잎이 없거나 시야 밖이면 건너뛰기
		if (chunks[i].count == 0 || !canSeeAABB(planes, chunks[i].min, chunks[i].max))
			continue;
		size_t base = chunks[i].first * sizeof(GrassInstance);

		// location 1
		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)(base + offsetof(GrassInstance, pos)));

		// location 2
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)(base + offsetof(GrassInstance, h)));

		// 카메라와의 거리로 lod 계산
		glm::vec3 nearest = glm::clamp(viewPos, chunks[i].min, chunks[i].max);
		float d = glm::distance(viewPos, nearest);
		float ratio = glm::mix(1.0f, lodMinRatio, glm::clamp((d - lodNear) / (lodFar - lodNear), 0.0f, 1.0f));
		int drawNum = glm::max(1, (int)(chunks[i].count * ratio));

		// lod 반영하여 그리기
		glDrawElementsInstanced(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0, drawNum);
		drawChunks++;
		drawBlades += drawNum;
	}
	//printf("%d %d\n", drawChunks, drawBlades);
	glBindVertexArray(0);
}
