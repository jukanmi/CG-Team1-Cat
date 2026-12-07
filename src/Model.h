#pragma once

#include <vector>
#include <string>
#include <memory>

#include <Geometry.h>
#include <BVH.h>
#include <glm/gtc/quaternion.hpp>


// [역할] Model: Assimp로 OBJ 모델 파일을 읽어 TriMesh 묶음으로 만든다
// Assimp 기반 OBJ 모델 로더
// - Model::load(path) 하나로 모든 메쉬 로딩 (main.cpp에 로딩 함수 두지 않음)
// - Assimp include는 Model.cpp에만 둠
// - std::vector<TriMesh> meshes 소유, draw(ShaderProgram&)로 전부 렌더
// - 플래그: aiProcess_Triangulate | GenSmoothNormals | FlipUVs | JoinIdenticalVertices
// - aiNode 재귀 순회 (processNode / processMesh)
//   1. 정점/법선/UV 복사 (mTextureCoords[0] == nullptr이면 (0,0))
//   2. 인덱스 복사
//   3. 재질 Kd, diffuse 텍스처 경로 읽기 (map_Kd는 파일명만 떼서 모델 폴더에 붙임)
//   4. initGL()
// - 로드 후 scaleObjectWithBBox(true)로 크기/위치 정규화
// - BVH용 원본 정점/인덱스 접근 가능하게 보관
// - 주의: GL 컨텍스트 필요 → gladLoadGLLoader 이후에만 호출
// - 스킨드 메쉬(FBX 본 애니메이션): CPU 스키닝. animate(t)가 정점을 변형해 VBO만 갱신
//   mesh.vertices/normals는 정규화된 바인드 포즈 그대로 → BVH(충돌·피킹)는 갱신되지 않음

namespace Assimp { class Importer; }

// 스킨드 메쉬 하나의 스키닝 데이터 (meshes와 같은 인덱스, 본 없는 메쉬는 bones가 빔)
struct SkinData
{
	std::vector<glm::vec3> pos, nrm;     // aiMesh 원본 (메쉬 공간)
	std::vector<glm::ivec4> ids;          // 정점별 본 인덱스 (최대 4개, LimitBoneWeights)
	std::vector<glm::vec4> weights;       // 합 = 1로 정규화
	std::vector<std::string> bones;       // 본(노드) 이름
	std::vector<glm::mat4> offsets;       // 본 offset 행렬 (메쉬 공간 → 본 공간)
	glm::mat4 nodeXf = glm::mat4(1.0f);   // 메쉬 노드 변환 (가중치 없는 정점용)
};

class Model
{
public:
	std::vector<TriMesh> meshes; // Model owns meshes, draw() renders all
	glm::mat4 transform; // 배치 각도
	glm::vec3 bboxMin = glm::vec3(), bboxMax = glm::vec3(); // bounding box of the model

	bool load(const std::string& path); // Load model from file
	void draw(const ShaderProgram& shader); // Render all meshes
	void animate(float seconds);            // 애니메이션 클립(Idle 우선)의 seconds 시점 포즈로 VBO 갱신. 본 없으면 아무것도 안 함

	std::vector<SkinData> skins;            // meshes와 같은 인덱스
	std::shared_ptr<Assimp::Importer> importer; // 스킨드 모델이면 aiScene(노드 트리·애니메이션)을 계속 들고 있음
	int animIndex = -1;                     // 재생할 aiAnimation 인덱스 (-1 = 없음)
	glm::vec3 normOffset = glm::vec3(0.0f); // load 때 정규화: v' = (v - normOffset) * normScale
	float normScale = 1.0f;

	Model() : transform(1.0f) {} // Default constructor
	Model(const std::string& path) : transform(1.0f) { load(path); } // Load on construction
};

struct Animal
{
	Model model;          // model.transform = 동물 배치 (Arcball이 회전·확대 시 수정)
	glm::vec3 position;   // 전시대 위치 (바닥 기준). 동물이 회전해도 전시대는 고정
	glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f); // 회전 (Arcball이 쿼터니언을 누적)
	float scale = 1.0f;   // 균등 크기
	std::string name;     // UI 표시용
	std::string info;     // UI 표시용 설명
};