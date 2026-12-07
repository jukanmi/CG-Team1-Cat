// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다

#include "Scene.h"
#include "ShaderProgram.h"

#include <cfloat>
#include <iostream>

// 씬 배치 상수
static const float FLOOR_SIZE = 40.0f;
static const float ANIMAL_SCALE = 1.5f;   // Model은 가장 긴 변 = 1로 정규화돼 있음
static const float SPACING = 4.0f;        // 같은 강둑 동물 간격 (z축)
static const float RIVER_WIDTH = 5.0f;   // 강 폭 (x방향, 중앙 z축을 따라 흐름)
static const float BRIDGE_Z = 4.0f;      // 다리 중심 z (동물 줄 반대편)
static const float BRIDGE_W = 2.5f;       // 다리 폭 (z방향)
static const float ROW_Z = -9.0f;         // 첫 동물의 z 위치 (강둑을 따라 +z로 나열)

// 울타리: fence.obj는 정규화 후 길이(가장 긴 변) = 1, 길이 방향 = z축
static const float FENCE_TARGET_LEN = 2.0f; // 울타리 한 칸의 목표 길이 (실제 길이는 변에 딱 맞게 조정)
static const float FENCE_AREA = 30.0f;      // 울타리로 두르는 정사각형 한 변 (바닥 40보다 작게 → 그림자가 바닥 안에 떨어짐)
static const float FENCE_HEIGHT = 1.2f;   // 충돌용 벽 높이
static const float FENCE_WALL_T = 0.2f;   // 충돌용 벽 두께

// 농장: 왼쪽 강둑, 다리 건너편 (동물 줄과 안 겹치게). 정규화 후 가장 긴 변 = FARM_SCALE
static const float FARM_SCALE = 8.0f;
static const glm::vec3 FARM_POS = glm::vec3(-9.0f, 0.0f, 10.0f);

// 전시할 동물 목록. 에셋 추가 시 여기에 한 줄씩
struct AnimalEntry { const char* path; const char* name; const char* info; };
static const AnimalEntry ANIMAL_LIST[] = {
	{ "assets/models/Pig.fbx", "Pig", "Domestic pig." },
	{ "assets/models/Cow.fbx", "Cow", "Domestic cow." },
	{ "assets/models/Horse.fbx", "Horse", "Domestic horse." },
	{ "assets/models/Llama.fbx", "Llama", "Domestic llama." },
	{ "assets/models/Sheep.fbx", "Sheep", "Domestic sheep." },
};

bool Scene::init()
{
	if (!createPlaneMesh(FLOOR_SIZE, FLOOR_SIZE, floor)) // 바닥 생성
		return false;

	floor.segColor = glm::vec3(0.28f, 0.24f, 0.14f); // 바닥 색 >> 현수: 이제 풀밭이 아니라 바닥이라 흙 색깔로 바꿈

	if (!createPlaneMesh(RIVER_WIDTH, FLOOR_SIZE, river))
		return false;
	river.segColor = glm::vec3(0.05f, 0.18f, 0.28f); // 짙은 물색
	river.modelTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.02f, 0.0f)); // 바닥 위로 살짝 (z-fighting 방지)

	// 다리: 강 폭과 같은 길이의 상판 + 양옆 난간. 강 폭 방향 = x
	const float bridgeLen = RIVER_WIDTH; // 강 폭과 딱 맞춤 (풀 위로 안 나감)
	if (!createBoxMesh(bridgeLen, 0.15f, BRIDGE_W, bridgeDeck) || !createBoxMesh(bridgeLen, 0.5f, 0.1f, bridgeRail))
		return false;
	bridgeDeck.segColor = bridgeRail.segColor = glm::vec3(0.45f, 0.3f, 0.16f); // 나무색
	spawnPos = glm::vec3(0.0f, 1.5f, BRIDGE_Z); // 다리 한가운데 (눈높이 1.5)
	bridgeDeck.modelTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.15f, BRIDGE_Z));

	GrassParams p;
	p.riverHalfWidth = 0.5f * RIVER_WIDTH; // 풀 영역 = 강 영역 (같은 폭)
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

	// 강 양쪽 강둑에 번갈아 배치 (짝수=왼쪽, 홀수=오른쪽). 오른쪽은 z를 2 엇갈리게
	const float bankX = 0.5f * RIVER_WIDTH + 2.5f; // 강 가장자리에서 2.5 떨어진 곳
	for (size_t i = 0; i < animals.size(); i++) {
		Animal& a = animals[i];
		float side = (i % 2 == 0) ? -1.0f : 1.0f;
		a.position = glm::vec3(side * bankX, 0.0f, ROW_Z + SPACING * (i / 2) + ((i % 2) ? 2.0f : 0.0f));
		a.model.transform = glm::translate(glm::mat4(1.0f), a.position)
			* glm::scale(glm::mat4(1.0f), glm::vec3(ANIMAL_SCALE));
	}

	// 바닥 중앙 FENCE_AREA x FENCE_AREA 테두리를 따라 울타리 한 바퀴
	fenceTransforms.clear();
	if (fence.load("assets/models/fence.obj")) {
		const float half = 0.5f * FENCE_AREA;                         // 울타리 사각형의 반 변
		const float side = 2.0f * half;
		const int count = glm::max(1, (int)glm::round(side / FENCE_TARGET_LEN)); // 한 변의 칸 수
		const float len = side / count;                               // 칸 길이 = 변에 빈틈없이 맞춤
		const glm::mat4 S = glm::scale(glm::mat4(1.0f), glm::vec3(len));
		const glm::mat4 R90 = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0, 1, 0)); // z방향 → x방향

		for (int k = 0; k < count; k++) {
			float t = -half + len * (k + 0.5f); // 칸 중심의 변 위 좌표
			// 앞/뒤 변 (x방향으로 뻗음). 강과 겹치는 칸은 제외
			if (glm::abs(t) - 0.5f * len >= 0.5f * RIVER_WIDTH) {
				fenceTransforms.push_back(glm::translate(glm::mat4(1.0f), glm::vec3(t, 0, -half)) * R90 * S);
				fenceTransforms.push_back(glm::translate(glm::mat4(1.0f), glm::vec3(t, 0,  half)) * R90 * S);
			}
			// 왼/오른 변 (z방향으로 뻗음)
			fenceTransforms.push_back(glm::translate(glm::mat4(1.0f), glm::vec3(-half, 0, t)) * S);
			fenceTransforms.push_back(glm::translate(glm::mat4(1.0f), glm::vec3( half, 0, t)) * S);
		}
	}

	if (farm.load("assets/models/Farm.obj"))
		farm.transform = glm::translate(glm::mat4(1.0f), FARM_POS)
			* glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0, 1, 0)) // 위에서 봤을 때 시계방향 90도
			* glm::scale(glm::mat4(1.0f), glm::vec3(FARM_SCALE));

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

	// 강 충돌: 강을 걸어 건널 수 없게 막되, 다리 구간(BRIDGE_W)만 비움
	{
		const float rh = 0.5f * RIVER_WIDTH, bh = 0.5f * BRIDGE_W, h = 0.5f;
		animalBVH.addTerrain(bvh::AABB(glm::vec3(-rh, 0, -hf), glm::vec3(rh, h, BRIDGE_Z - bh)));
		animalBVH.addTerrain(bvh::AABB(glm::vec3(-rh, 0, BRIDGE_Z + bh), glm::vec3(rh, h, hf)));
	}

	// 울타리 벽 충돌: 울타리 사각형 변마다 얇은 박스 하나 (플레이어·동물이 못 넘어감)
	if (!fenceTransforms.empty()) {
		const float fh = 0.5f * FENCE_AREA, h = FENCE_HEIGHT, t = FENCE_WALL_T;
		animalBVH.addTerrain(bvh::AABB(glm::vec3(-fh - t, 0, -fh - t), glm::vec3(fh + t, h, -fh + t)));
		animalBVH.addTerrain(bvh::AABB(glm::vec3(-fh - t, 0,  fh - t), glm::vec3(fh + t, h,  fh + t)));
		animalBVH.addTerrain(bvh::AABB(glm::vec3(-fh - t, 0, -fh - t), glm::vec3(-fh + t, h, fh + t)));
		animalBVH.addTerrain(bvh::AABB(glm::vec3( fh - t, 0, -fh - t), glm::vec3( fh + t, h, fh + t)));
	}

	// 농장 충돌: 로컬 bbox 8개 꼭짓점을 월드로 변환한 AABB (90도 단위 회전이라 딱 맞음)
	if (!farm.meshes.empty()) {
		glm::vec3 lo(FLT_MAX), hi(-FLT_MAX);
		for (int i = 0; i < 8; i++) {
			glm::vec3 c((i & 1) ? farm.bboxMax.x : farm.bboxMin.x, (i & 2) ? farm.bboxMax.y : farm.bboxMin.y, (i & 4) ? farm.bboxMax.z : farm.bboxMin.z);
			glm::vec3 p = glm::vec3(farm.transform * glm::vec4(c, 1.0f));
			lo = glm::min(lo, p);
			hi = glm::max(hi, p);
		}
		animalBVH.addTerrain(bvh::AABB(lo, hi));
	}

	std::cout << "Scene: " << animals.size() << " animals, " << fenceTransforms.size() << " fence segments\n";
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
	for (const glm::mat4& xf : fenceTransforms) {
		const glm::vec3& lo = fence.bboxMin;
		const glm::vec3& hi = fence.bboxMax;
		for (int i = 0; i < 8; i++) {
			glm::vec3 c((i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z);
			glm::vec3 p = glm::vec3(xf * glm::vec4(c, 1.0f));
			casterMin = glm::min(casterMin, p);
			casterMax = glm::max(casterMax, p);
		}
	}
	if (!farm.meshes.empty()) {
		for (int i = 0; i < 8; i++) {
			glm::vec3 c((i & 1) ? farm.bboxMax.x : farm.bboxMin.x, (i & 2) ? farm.bboxMax.y : farm.bboxMin.y, (i & 4) ? farm.bboxMax.z : farm.bboxMin.z);
			glm::vec3 p = glm::vec3(farm.transform * glm::vec4(c, 1.0f));
			casterMin = glm::min(casterMin, p);
			casterMax = glm::max(casterMax, p);
		}
	}
	if (animals.empty() && fenceTransforms.empty() && farm.meshes.empty()) {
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

	shader.setFloat("specStrength", 0.3f);
	shader.setFloat("shininess", 32.0f);
	floor.render(shader);

	// 울타리: 같은 모델을 칸마다 transform만 바꿔 그림
	for (const glm::mat4& xf : fenceTransforms) {
		fence.transform = xf;
		fence.draw(shader);
	}

	farm.draw(shader);

	// 다리: 상판 + 난간 2개
	bridgeDeck.render(shader);
	for (float s : { -1.0f, 1.0f }) {
		bridgeRail.modelTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.475f, BRIDGE_Z + s * (0.5f * BRIDGE_W - 0.05f)));
		bridgeRail.render(shader);
	}

	drawAnimals(shader);
}

// 강: water 셰이더(use/view/projection/조명 uniform은 호출하는 쪽에서)
void Scene::drawRiver(const ShaderProgram& water)
{
	river.render(water);
}

// 동물만 (반사 패스에서도 사용). 조명 uniform은 draw()와 같게 설정
void Scene::drawAnimals(const ShaderProgram& shader)
{
	shader.setVec3("lightDir", light.dir);
	shader.setVec3("lightColor", light.color);
	shader.setFloat("lightIntensity", light.intensity);
	shader.setInt("lightOn", light.on);
	shader.setInt("shadowOn", light.shadow);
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
