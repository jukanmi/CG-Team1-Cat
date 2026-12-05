// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다

#include "Scene.h"
#include "ShaderProgram.h"

#include <cfloat>
#include <iostream>

// 씬 배치 상수
static const float FLOOR_SIZE = 40.0f;
static const float ANIMAL_SCALE = 1.5f;   // Model은 가장 긴 변 = 1로 정규화돼 있음
static const float SPACING = 3.0f;        // 전시대 간격 (x축)
static const float ROW_Z = -4.0f;         // 전시대 줄의 z 위치

// 전시할 동물 목록. 에셋 추가 시 여기에 한 줄씩
struct AnimalEntry { const char* path; const char* name; const char* info; };
static const AnimalEntry ANIMAL_LIST[] = {
	{ "assets/models/Pig.obj", "Pig", "Domestic pig." },
	{ "assets/models/Cow.obj", "Cow", "Domestic cow." },
	{ "assets/models/Horse.obj", "Horse", "Domestic horse." },
	{ "assets/models/Llama.obj", "Llama", "Domestic llama." },
	{ "assets/models/Sheep.obj", "Sheep", "Domestic sheep." },
};

bool Scene::init()
{
	if (!createPlaneMesh(FLOOR_SIZE, FLOOR_SIZE, floor)) // 바닥 생성
		return false;

	floor.segColor = glm::vec3(0.28f, 0.24f, 0.14f); // 바닥 색 >> 현수: 이제 풀밭이 아니라 바닥이라 흙 색깔로 바꿈

	GrassParams p;
	// createPlaneMesh에 쓰인 width와 depth 맞춰줘야됨
	p.planeWidth = FLOOR_SIZE;
	p.planeDepth = FLOOR_SIZE;
	if (!grass.generate(p)) // 풀밭 생성
		return false;

	// 동물 로드: 실패한 모델은 경고만 하고 건너뜀 (씬 전체는 계속 뜨게)
	animals.clear();
	for (const AnimalEntry& e : ANIMAL_LIST) {
		Animal a;
		if (!a.model.load(e.path))
			continue;
		a.name = e.name;
		a.info = e.info;
		animals.push_back(std::move(a));
	}

	// x축으로 한 줄, 가운데 정렬. 동물은 전시대 윗면에 올림 (Model 바닥 y = 0)
	float startX = -0.5f * SPACING * (animals.size() - 1);
	for (size_t i = 0; i < animals.size(); i++) {
		Animal& a = animals[i];
		a.position = glm::vec3(startX + SPACING * i, 0.0f, ROW_Z);
		a.model.transform = glm::translate(glm::mat4(1.0f), a.position)
			* glm::scale(glm::mat4(1.0f), glm::vec3(ANIMAL_SCALE));
	}

	// 배치가 끝난 뒤 트리 구축: add()가 Model마다 삼각형 BVH(로컬, 1번만)를 만들고, build()가 월드 AABB로 상위 트리 구성
	// 동물마다 빠짐없이 add해야 BVH 인덱스 = animals 인덱스
	// animals는 여기서 더 push_back하지 않음 (Model 포인터가 무효가 되지 않게)
	animalBVH.clear(); // init을 다시 부른 경우 이전 것 해제
	for (Animal& a : animals)
		animalBVH.add(&a.model);
	animalBVH.build();

	// 지형: 바닥 (y = 0 평면, 두께 1). 윗면을 FLOOR_EPS만큼 내려서 바닥에 서 있는 동물·플레이어는 안 걸리고 파고들 때만 걸리게
	const float FLOOR_EPS = 1e-3f;
	float hf = 0.5f * FLOOR_SIZE;
	animalBVH.addTerrain(bvh::AABB(glm::vec3(-hf, -1.0f, -hf), glm::vec3(hf, -FLOOR_EPS, hf)));

	std::cout << "Scene: " << animals.size() << " animals\n";
	return true;
}

void Scene::computeBounds(glm::vec3& casterMin, glm::vec3& casterMax,
                          glm::vec3& sceneMin, glm::vec3& sceneMax) const
{
	float h = 0.5f * FLOOR_SIZE;
	sceneMin = glm::vec3(-h, 0.0f, -h);
	sceneMax = glm::vec3(h, 0.0f, h);

	casterMin = glm::vec3(FLT_MAX);
	casterMax = glm::vec3(-FLT_MAX);
	for (const Animal& a : animals) {
		const glm::vec3& lo = a.model.bboxMin;
		const glm::vec3& hi = a.model.bboxMax;
		for (int i = 0; i < 8; i++) {
			glm::vec3 c((i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z);
			glm::vec3 p = glm::vec3(a.model.transform * glm::vec4(c, 1.0f));
			casterMin = glm::min(casterMin, p);
			casterMax = glm::max(casterMax, p);
		}
	}
	if (animals.empty()) {
		casterMin = sceneMin;
		casterMax = sceneMax;
	}

	sceneMin = glm::min(sceneMin, casterMin);
	sceneMax = glm::max(sceneMax, casterMax);
}

// shader.use()와 view/projection 설정은 호출하는 쪽(main)에서. 섀도 패스에서 depth 셰이더로 불러도 됨
// (depth 셰이더에 없는 uniform은 무시됨)
void Scene::draw(const ShaderProgram& shader)
{
	shader.setVec3("lightDir", light.dir);
	shader.setVec3("lightColor", light.color);
	shader.setFloat("lightIntensity", light.intensity);
	shader.setInt("lightOn", light.on);
	shader.setInt("shadowOn", light.shadow);
	shader.setInt("highlight", 0);

	floor.render(shader);
	grass.draw(shader); // 풀밭 그리기

	for (size_t i = 0; i < animals.size(); i++) {
		Animal& a = animals[i];


		shader.setInt("highlight", (int)i == selected);
		a.model.draw(shader);
		shader.setInt("highlight", 0);
	}
}

int Scene::pick(const glm::vec3& origin, const glm::vec3& dir) const
{
	bvh::Ray ray{origin, dir};
	bvh::HitRecord rec;
	return animalBVH.hit(ray, 0.0f, FLT_MAX, rec); // 리프 인덱스 = animals 인덱스
}
