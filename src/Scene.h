#pragma once

#include <Primitives.h>
#include <Model.h>

#include <string>
#include <vector>

// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다
// 씬 구성 및 렌더링
// - 바닥(Primitives::createPlaneMesh), 전시대(createBoxMesh), 동물 Model 5개 배치
// - 방향광 파라미터(방향, 색상, 세기, on/off) 보관 → UI에서 수정
// - Scene::draw(ShaderProgram&): 조명 uniform 설정 후 모든 오브젝트 렌더
// - 선택된 동물 인덱스 보관 (Picking 결과), 하이라이트 표시

struct Animal
{
	Model model;          // model.transform = 동물 배치 (Arcball이 회전·확대 시 수정)
	glm::vec3 position;   // 전시대 위치 (바닥 기준). 동물이 회전해도 전시대는 고정
	std::string name;     // UI 표시용
	std::string info;     // UI 표시용 설명
};

struct DirLight
{
	glm::vec3 dir = glm::vec3(-0.5f, -1.0f, -0.3f); // 빛이 향하는 방향 (셰이더에서 normalize)
	glm::vec3 color = glm::vec3(1.0f);
	float intensity = 1.0f;
	bool on = true;
};

class Scene
{
public:
	TriMesh floor;
	std::vector<Animal> animals;
	DirLight light;
	int selected = -1;           // 선택된 동물 인덱스 (-1 = 없음), Picking이 설정

	bool init();                            // GL 컨텍스트 이후 호출: 바닥/전시대 생성, 동물 로드·배치
	void draw(const ShaderProgram& shader); // 조명 uniform 설정 후 바닥·전시대·동물 렌더 (선택 동물은 highlight)
};
