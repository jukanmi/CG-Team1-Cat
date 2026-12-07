// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다

#include "Scene.h"
#include "ShaderProgram.h"

#include <cfloat>
#include <iostream>

// 씬 배치 상수
static const float FLOOR_SIZE = 40.0f;
static const float ANIMAL_SCALE = 1.5f;   // Model은 가장 긴 변 = 1로 정규화돼 있음
static const float RIVER_WIDTH = 5.0f;   // 강 폭 (x방향, 중앙 z축을 따라 흐름)
static const float BRIDGE_Z = 4.0f;      // 다리 중심 z (동물 줄 반대편)
static const float BRIDGE_W = 2.5f;       // 다리 폭 (z방향)

// 울타리: fence.obj는 정규화 후 길이(가장 긴 변) = 1, 길이 방향 = z축
static const float FENCE_TARGET_LEN = 2.0f; // 울타리 한 칸의 목표 길이 (실제 길이는 변에 딱 맞게 조정)
static const float FENCE_AREA = 30.0f;      // 울타리로 두르는 정사각형 한 변 (바닥 40보다 작게 → 그림자가 바닥 안에 떨어짐)
static const float FENCE_HEIGHT = 1.2f;   // 충돌용 벽 높이
static const float FENCE_WALL_T = 0.2f;   // 충돌용 벽 두께

// 지형·소품 목록. 한 줄 추가하면 로드 → 배치 → 월드 AABB를 충돌 지형으로 등록 → 그림자 범위에 포함
// rotY = 위에서 봤을 때 시계방향 각도(도), scale = 정규화 후 가장 긴 변 길이
// AABB라 90도 단위 회전이 아니면 충돌 박스가 모델보다 커짐
//
// 배치 좌표계 (위에서 본 지도 기준)
// - 강은 z축을 따라 흐름 (x = -2.5 ~ 2.5), 다리는 z = BRIDGE_Z
// - x < 0 = 농장 쪽(앞마당), x > 0 = 강 건너편. 앞마당에서 강을 볼 때 오른쪽 = +z
// - 농장 현관 → 다리 → 강 건너편으로 이어지는 길목(대략 x -7~-2.5, z -4~6 / 강 건너 z 2~6)은 비워 둠
struct PropEntry { const char* path; glm::vec3 pos; float rotY; float scale; };
static const char* TREE_A = "assets/models/Tree by Poly by Google - 6pwiq7hSrHr.fbx";
static const char* TREE_B = "assets/models/Tree by Quaternius - b0boebSV1r.fbx";
static const PropEntry PROP_LIST[] = {
	{ "assets/models/Farm.obj", glm::vec3(-10.8f, 0.0f, -8.0f), 90.0f, 8.0f }, // 농장 건물: 앞마당 왼쪽 구석

	// 강 건너 오른쪽 숲 (얼룩말 뒤)
	{ TREE_B, glm::vec3(10.5f, 0.0f, 10.0f),   0.0f, 4.5f },
	{ TREE_A, glm::vec3(13.0f, 0.0f,  8.5f),  40.0f, 4.0f },
	{ TREE_B, glm::vec3(13.5f, 0.0f, 12.5f),  70.0f, 5.0f },
	{ TREE_A, glm::vec3(10.8f, 0.0f, 13.5f), 120.0f, 4.2f },
	{ TREE_B, glm::vec3(17.0f, 0.0f, 11.0f), 200.0f, 5.0f },
	{ TREE_A, glm::vec3(16.5f, 0.0f, 16.5f), 250.0f, 4.5f },
	{ TREE_B, glm::vec3(12.0f, 0.0f, 17.5f),  10.0f, 4.8f },
	{ TREE_A, glm::vec3( 7.5f, 0.0f, 17.0f),  90.0f, 4.0f },
	{ TREE_B, glm::vec3(17.5f, 0.0f,  5.0f), 300.0f, 4.5f },

	// 앞마당 왼쪽 가장자리 (농장·소 뒤)
	{ TREE_A, glm::vec3(-17.0f, 0.0f, -12.0f),  30.0f, 4.5f },
	{ TREE_B, glm::vec3(-17.5f, 0.0f,  -5.0f), 160.0f, 4.8f },
	{ TREE_A, glm::vec3(-16.5f, 0.0f, -17.0f), 220.0f, 4.0f },
	{ TREE_B, glm::vec3(-10.0f, 0.0f, -17.5f),  80.0f, 5.0f },
	{ TREE_A, glm::vec3( -5.0f, 0.0f, -17.0f), 140.0f, 4.2f },

	// 앞마당 오른쪽 가장자리 (양 우리 뒤)
	{ TREE_B, glm::vec3(-17.0f, 0.0f,  9.0f), 260.0f, 4.5f },
	{ TREE_A, glm::vec3(-17.5f, 0.0f, 15.5f),  20.0f, 4.8f },
	{ TREE_B, glm::vec3(-11.0f, 0.0f, 17.5f), 110.0f, 4.2f },
	{ TREE_A, glm::vec3( -5.5f, 0.0f, 17.0f), 330.0f, 4.0f },
};

// 모델 로컬 bbox 8개 꼭짓점을 xf로 변환해 월드 AABB로 감쌈
static void worldAABB(const Model& m, const glm::mat4& xf, glm::vec3& lo, glm::vec3& hi)
{
	lo = glm::vec3(FLT_MAX);
	hi = glm::vec3(-FLT_MAX);
	for (int i = 0; i < 8; i++) {
		glm::vec3 c((i & 1) ? m.bboxMax.x : m.bboxMin.x, (i & 2) ? m.bboxMax.y : m.bboxMin.y, (i & 4) ? m.bboxMax.z : m.bboxMin.z);
		glm::vec3 p = glm::vec3(xf * glm::vec4(c, 1.0f));
		lo = glm::min(lo, p);
		hi = glm::max(hi, p);
	}
}

// 동물 종류. scale = ANIMAL_SCALE에 곱하는 종별 크기 (모델은 가장 긴 변 = 1로 정규화돼 있어 종끼리 크기가 같아짐)
struct Species { const char* path; const char* name; const char* info; float scale; };
static const Species PIG   = { "assets/models/Pig.fbx",   "Pig",   "Domestic pig.",   0.75f };
static const Species COW   = { "assets/models/Cow.fbx",   "Cow",   "Domestic cow.",   1.0f };
static const Species HORSE = { "assets/models/Horse.fbx", "Horse", "Domestic horse.", 1.1f };
static const Species LLAMA = { "assets/models/Llama.fbx", "Llama", "Domestic llama.", 1.1f };
static const Species SHEEP = { "assets/models/Sheep.fbx", "Sheep", "Domestic sheep.", 0.75f };
static const Species PUG   = { "assets/models/Pug.fbx",   "Pug",   "Pug, the farm dog.", 0.45f };
static const Species ZEBRA = { "assets/models/Zebra.fbx", "Zebra", "Plains zebra.",   1.0f };

// 동물 배치. rotY = 위에서 봤을 때 시계방향 각도(도). 모델 머리는 +z → 0=+z, 90=-x(농장 쪽), -90=+x(강 건너 쪽), 180=-z
// size = 개체 크기 (0.7~0.8 = 새끼)
struct AnimalPlacement { const Species* sp; float x, z, rotY, size; };
static const AnimalPlacement ANIMAL_LIST[] = {
	// 농장 현관 앞 퍼그: 길목 쪽(다리 방향)을 바라봄
	{ &PUG, -5.8f, -3.4f, -45.0f, 1.0f },

	// 농장 옆 돼지 우리 (PIG_PEN): 2마리씩 짝
	{ &PIG, -13.0f, -0.8f,   30.0f, 1.0f },
	{ &PIG, -11.8f,  0.0f, -150.0f, 0.75f },
	{ &PIG, -11.0f,  1.9f,  -90.0f, 1.0f },
	{ &PIG, -12.8f,  2.1f,   60.0f, 1.0f },

	// 앞마당 강변 풀밭 소: 2마리는 강 쪽, 2마리는 뒤쪽
	{ &COW, -4.0f, -13.0f, -90.0f, 1.0f },
	{ &COW, -4.3f,  -9.0f, -60.0f, 1.0f },
	{ &COW, -6.0f, -11.5f, 160.0f, 1.0f },
	{ &COW, -9.5f, -13.6f, 100.0f, 1.0f },

	// 앞마당 오른쪽 양 우리 (SHEEP_PEN): 가운데 4, 구석 2(새끼)
	{ &SHEEP,  -9.5f,  9.5f,   20.0f, 1.0f },
	{ &SHEEP,  -7.8f, 11.2f,  200.0f, 1.0f },
	{ &SHEEP, -10.8f, 11.6f,  -70.0f, 1.0f },
	{ &SHEEP,  -8.2f,  8.6f,  120.0f, 1.0f },
	{ &SHEEP, -12.6f, 13.2f,   45.0f, 0.7f },
	{ &SHEEP,  -6.0f,  7.4f, -100.0f, 0.8f },

	// 강 건너 중앙 들판 말: 넓게 띄우고 방향 제각각
	{ &HORSE,  8.0f, -3.0f,   60.0f, 1.0f },
	{ &HORSE, 11.5f,  0.5f, -120.0f, 1.0f },
	{ &HORSE,  6.0f,  9.0f,  170.0f, 1.0f },

	// 강 건너 왼쪽 구석 라마: 가장자리에 나란히
	{ &LLAMA, 12.8f, -12.8f, -30.0f, 1.0f },
	{ &LLAMA, 11.0f, -12.2f, -10.0f, 1.0f },

	// 강 건너 오른쪽 끝 얼룩말: 숲 경계
	{ &ZEBRA, 7.5f, 12.5f,  80.0f, 1.0f },
	{ &ZEBRA, 8.0f, 10.3f, 110.0f, 1.0f },
};

// 우리(울타리 사각형): x0,z0 ~ x1,z1, gate = 출입구 변 (0=-z, 1=+x, 2=+z, 3=-x)
struct PenEntry { float x0, z0, x1, z1; int gate; };
static const PenEntry PEN_LIST[] = {
	{ -14.5f, -2.0f,  -9.5f,  3.5f, 1 }, // 돼지 우리: 출입구는 길목 쪽(+x)
	{ -13.8f,  6.5f,  -5.0f, 14.2f, 0 }, // 양 우리: 출입구는 다리 쪽(-z)
};

// 축 정렬 울타리 한 줄 (a → b). 칸 길이를 변에 딱 맞추고, 칸마다 충돌 벽 박스 하나. gate면 가운데 칸 비움
static void addFenceLine(glm::vec2 a, glm::vec2 b, bool gate,
	std::vector<glm::mat4>& xfs, std::vector<bvh::AABB>& walls)
{
	glm::vec2 d = b - a;
	float L = glm::length(d);
	int n = glm::max(1, (int)glm::round(L / FENCE_TARGET_LEN));
	float len = L / n;
	bool alongX = glm::abs(d.x) > glm::abs(d.y);
	glm::mat4 R = alongX ? glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0, 1, 0)) : glm::mat4(1.0f); // fence.obj 길이 방향 = z
	glm::vec2 half = alongX ? glm::vec2(0.5f * len, FENCE_WALL_T) : glm::vec2(FENCE_WALL_T, 0.5f * len);

	for (int k = 0; k < n; k++) {
		if (gate && k == n / 2)
			continue;
		glm::vec2 c = a + d * ((k + 0.5f) / n);
		xfs.push_back(glm::translate(glm::mat4(1.0f), glm::vec3(c.x, 0, c.y)) * R * glm::scale(glm::mat4(1.0f), glm::vec3(len)));
		walls.push_back(bvh::AABB(glm::vec3(c.x - half.x, 0, c.y - half.y), glm::vec3(c.x + half.x, FENCE_HEIGHT, c.y + half.y)));
	}
}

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
	// ponytail: 마리마다 FBX를 새로 로드 (스키닝이 메쉬 VBO를 직접 덮어써서 같은 Model을 공유하면 같이 움직임)
	// 로딩이 느려지면 종별로 aiScene/스킨 데이터는 공유하고 VBO만 따로 만들 것
	animals.clear();
	for (const AnimalPlacement& e : ANIMAL_LIST) {
		Animal a;
		if (!a.model.load(e.sp->path))
			continue;
		a.name = e.sp->name;
		a.info = e.sp->info;
		a.position = glm::vec3(e.x, 0.0f, e.z);
		a.model.transform = glm::translate(glm::mat4(1.0f), a.position)
			* glm::rotate(glm::mat4(1.0f), glm::radians(-e.rotY), glm::vec3(0, 1, 0))
			* glm::scale(glm::mat4(1.0f), glm::vec3(ANIMAL_SCALE * e.sp->scale * e.size));
		animals.push_back(std::move(a));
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

	// 우리 울타리 (같은 fence 모델, 칸마다 충돌 박스)
	std::vector<bvh::AABB> penWalls;
	if (!fence.meshes.empty())
		for (const PenEntry& p : PEN_LIST) {
			glm::vec2 c[4] = { {p.x0, p.z0}, {p.x1, p.z0}, {p.x1, p.z1}, {p.x0, p.z1} }; // -z, +x, +z, -x 변 순서
			for (int s = 0; s < 4; s++)
				addFenceLine(c[s], c[(s + 1) % 4], s == p.gate, fenceTransforms, penWalls);
		}

	// 지형·소품: 실패한 모델은 건너뜀
	props.clear();
	for (const PropEntry& e : PROP_LIST) {
		Model m;
		if (!m.load(e.path))
			continue;
		m.transform = glm::translate(glm::mat4(1.0f), e.pos)
			* glm::rotate(glm::mat4(1.0f), glm::radians(-e.rotY), glm::vec3(0, 1, 0)) // y축 음의 회전 = 위에서 봤을 때 시계방향
			* glm::scale(glm::mat4(1.0f), glm::vec3(e.scale));
		props.push_back(std::move(m));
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

	for (const bvh::AABB& w : penWalls)
		animalBVH.addTerrain(w);

	// 지형·소품 충돌: 모델마다 월드 AABB 하나 (삼각형 단위 검사 없음)
	for (const Model& m : props) {
		glm::vec3 lo, hi;
		worldAABB(m, m.transform, lo, hi);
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
	for (const Model& m : props) {
		glm::vec3 lo, hi;
		worldAABB(m, m.transform, lo, hi);
		casterMin = glm::min(casterMin, lo);
		casterMax = glm::max(casterMax, hi);
	}
	if (animals.empty() && fenceTransforms.empty() && props.empty()) {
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

	for (Model& m : props)
		m.draw(shader);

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
