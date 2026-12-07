#pragma once

// [역할] Grass: 풀잎을 절차적으로 수천개 만들어 풀밭 하나를 만들어냄
// 절차적 풀밭
// 풀잎 메쉬 하나 만들고 인스턴싱으로 풀밭 채워나가기. 베지에곡선 계산은 정점 셰이더에서 함.

#include <Geometry.h>
#include "ShaderProgram.h"


// GrassParams: 풀밭을 만들 때 쓸 설정값
// planeWidth, planeDepth: 풀밭 가로세로 길이(= Scene.cpp의 FLOOR_SIZE 정사각형과 맞추기)
// bladeCount: 풀밭의 풀잎 개수
// bladeBaseWidth, segments: 풀잎 밑동 폭, 베지에곡선을 몇등분할지
// minH, maxH: 풀잎 높이 범위
// maxLean: 풀잎 끝이 휘는 정도
// seed: 난수 시드
// chunkSize: 청크 사이즈
// lodNear, lodFar, lodMinRatio: lod를 안할 거리, lod를 최대로 할 거리, lod 최대로 할 때 그리는 비율
struct GrassParams
{
	float planeWidth = 40.0f;
	float planeDepth = 40.0f;
	float riverHalfWidth = 0.0f; // |x| < 이 값인 띠에는 풀을 안 심음 (강)
	int bladeCount = 500000;
	float bladeBaseWidth = 0.03f;
	int segments = 6;
	float minH = 0.15f;
	float maxH = 0.4f;
	float maxLean = 0.45f;
	unsigned seed = 42;
	float chunkSize = 5;
	float lodNear = 5.0f;
	float lodFar = 20.0f;
	float lodMinRatio = 0.15f;
};

// GrassChunk: 풀밭을 청크로 나눠서 관리
// min, max: 청크를 감싸는 상자 끝과 끝 위치
// first: Grass.instances에서 해당 청크의 첫번째 풀잎 인덱스
// count: 청크에 든 풀잎 개수
struct GrassChunk
{
	glm::vec3 min;
	glm::vec3 max;
	int first;
	int count;
};

// GrassInstance: 각각의 풀잎이 갖고 있는 정보
// 위치, 회전각도(라디안), 높이, 휘는 정도
struct GrassInstance
{
	glm::vec3 pos;
	float angle;
	float h;
	float lean;
};

// 풀 전용 셰이더를 위한 조명 전방선언
struct DirLight;

// 프러스텀 컬링 (main의 동물 애니메이션 컬링도 사용)
void getPlanes(const glm::mat4& frustumMatrix, glm::vec4 planes[]);
bool canSeeAABB(const glm::vec4 planes[], glm::vec3 min, glm::vec3 max);

// 바람 최대 강도. 청크 가장자리 계산 때 쓰임
static const float MAX_WIND_STRENGTH = 0.5f;

// Grass: 인스턴싱 풀밭
// 베지에곡선, 폭, 회전은 grass.vert에서 계산
// 그림자는 받기만 함 (섀도 패스에서 제외)
// 바람 흔들림은 셰이더에서 time uniform으로
// 거리에 따라 LOD 적용. 청크의 풀잎들 일부를 덜 그리는 방식으로.
// - generate(): 기본 풀잎 1개(u, t 정점) + 풀잎별 인스턴스(위치, 회전, 높이, 휨) 생성 후 gpu 업로드
// - draw(): 전용셰이더(shaders/grass.vert/frag)로 보이는 청크만 glDrawElementsInstanced, 거리에 따라 그리는 개수 줄임
// - instances: 풀잎들 인스턴스 담고있음
// - basicVertices: 기본 풀잎의 정점 위치를 담고있음
// - basicIndices: 기본 풀잎의 인덱스 정보를 담고있음
// - vao, vbo, instanceVBO, ebo: 기본풀잎버퍼, 인스턴스버퍼, 인덱스버퍼
// - ShaderProgram shader: 풀잎 전용 셰이더
// - bladeBaseWidth: 풀잎 밑동 폭
// - chunks: 청크를 담고있음
// - drawChunks, drawBlades: 디버깅용
// - lodNear, lodFar, lodMinRatio: LOD를 안할 거리, LOD를 최대로 할 거리, 가장 먼 곳의 비율
// - windAngle, windSpeed, windWaveLength, windStrength: imgui에서 조절할 바람 파라미터
// - grassColor: 풀색깔

class Grass
{
public:
	std::vector<GrassInstance> instances;
	std::vector<glm::vec2> basicVertices;
	std::vector<unsigned int> basicIndices;
	GLuint vao = 0, vbo = 0, instanceVBO = 0, ebo = 0;
	int indexCount = 0, instanceCount = 0;
	ShaderProgram shader;
	float bladeBaseWidth;
	std::vector<GrassChunk> chunks;
	int drawChunks = 0, drawBlades = 0;
	float lodNear = 0;
	float lodFar = 0;
	float lodMinRatio = 0;
	float windAngle = 0, windSpeed = 2.0f, windWaveLength = 5.0f, windStrength = 0.1f;
	glm::vec3 grassColor = glm::vec3(0.35f, 0.55f, 0.25f);
	bool generate(const GrassParams& params);
	void draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3 viewPos,
		const glm::mat4& lightSpaceMatrix, const DirLight& light, float time);
private:
	void buildBasicBlade(int segments);
	void initInstancing();
};
