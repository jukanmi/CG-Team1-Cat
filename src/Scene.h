#pragma once

#include <Primitives.h>
#include <Model.h>
#include <Grass.h> // 현수: 씬에 풀 추가

#include <string>
#include <vector>

// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다
// 씬 구성 및 렌더링
// - 바닥(Primitives::createPlaneMesh), 전시대(createBoxMesh), 동물 Model 5개 배치
// - 방향광 파라미터(방향, 색상, 세기, on/off) 보관 → UI에서 수정
// - Scene::draw(ShaderProgram&): 조명 uniform 설정 후 모든 오브젝트 렌더
// - 선택된 동물 인덱스 보관 (pick 결과), 하이라이트 표시

// 모델 로컬 bbox를 xf로 변환한 월드 AABB
void worldAABB(const Model& m, const glm::mat4& xf, glm::vec3& lo, glm::vec3& hi);

struct DirLight
{
	glm::vec3 dir = glm::vec3(-0.5f, -1.0f, -0.3f); // 빛이 향하는 방향 (셰이더에서 normalize)
	glm::vec3 color = glm::vec3(1.0f);
	float intensity = 1.0f;
	bool on = true;
	bool shadow = true;
};

class Scene
{
public:
	TriMesh floor;
	TriMesh bridgeDeck, bridgeRail; // 다리 상판 / 난간 (난간은 transform만 바꿔 양쪽에 그림)
	glm::vec3 spawnPos = glm::vec3(0.0f, 1.5f, 0.0f); // 플레이어 시작 위치 (다리 위, init에서 설정)
	TriMesh river;               // 강 (z방향으로 가로지르는 띠, 반사광만)
	Grass grass; // 현수: 씬에 풀 추가
	std::vector<Animal> animals;
	bvh::BVH animalBVH;          // 동물 단위 트리. 리프 인덱스 = animals 인덱스 (animalBVH.get(i) = &animals[i].model)
	Model fence;                           // 울타리 모델 (한 번만 로드, 변환만 바꿔 여러 번 그림)
	std::vector<glm::mat4> fenceTransforms; // 울타리 한 칸(segment)마다의 배치 행렬
	std::vector<Model> props;              // 지형·소품 (PROP_LIST). 선택 불가, 충돌은 월드 AABB 하나
	DirLight light;
	bool wireframe = false;
	glm::vec3 skyHorizon = glm::vec3(0.5f, 0.7f, 0.9f);
	glm::vec3 skyZenith = glm::vec3(0.5f, 0.7f, 0.9f);
	int selected = -1;           // 선택된 동물 인덱스 (-1 = 없음), pick 결과

	bool init();                            // GL 컨텍스트 이후 호출: 바닥/전시대 생성, 동물 로드·배치
	void computeBounds(glm::vec3& casterMin, glm::vec3& casterMax,
	                   glm::vec3& sceneMin, glm::vec3& sceneMax) const;
	void drawAnimals(const ShaderProgram& shader);  // 동물만 (반사 패스용)
	void drawRiver(const ShaderProgram& water);     // 강 (water 셰이더)
	void draw(const ShaderProgram& shader); // 조명 uniform 설정 후 바닥·전시대·동물 렌더 (선택 동물은 highlight)

	// 월드 레이(origin, dir)에 가장 먼저 맞는 동물 인덱스, 없으면 -1
	// animalBVH 한 번 hit → 월드 AABB → 레이를 Model 로컬로 변환 → 삼각형까지 검사
	// dir은 정규화하지 않아도 됨 (camera.screenToRay 결과를 그대로 넘기면 됨)
	int pick(const glm::vec3& origin, const glm::vec3& dir) const;
};
