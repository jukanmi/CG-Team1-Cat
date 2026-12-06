#pragma once

#include <vector>
#include <string>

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

class Model
{
public:
	std::vector<TriMesh> meshes; // Model owns meshes, draw() renders all
	glm::mat4 transform; // 배치 각도
	glm::vec3 bboxMin = glm::vec3(), bboxMax = glm::vec3(); // bounding box of the model

	bool load(const std::string& path); // Load model from file
	void draw(const ShaderProgram& shader); // Render all meshes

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