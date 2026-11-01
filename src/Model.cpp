// [역할] Model: Assimp로 OBJ 모델 파일을 읽어 TriMesh 묶음으로 만든다


#include "Model.h"
#include "Texture.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <glm/gtc/type_ptr.hpp>

#include <cfloat>
#include <iostream>
#include "Scene.h"

// Assimp 행렬은 row-major, glm은 column-major
static glm::mat4 toGlm(const aiMatrix4x4& m)
{
	return glm::transpose(glm::make_mat4(&m.a1));
}

// aiMesh 하나 → TriMesh 하나. 노드 변환(xf)을 정점에 미리 곱해 모든 파츠를 같은 좌표계로 맞춘다
static void processMesh(const aiMesh* src, const aiScene* scene, const glm::mat4& xf,
	const std::string& dir, std::vector<TriMesh>& out)
{
	TriMesh mesh;
	glm::mat3 normalXf = glm::transpose(glm::inverse(glm::mat3(xf)));

	// 1. 정점 / 법선 / UV (UV 없으면 (0,0))
	for (unsigned i = 0; i < src->mNumVertices; i++) {
		const aiVector3D& p = src->mVertices[i];
		mesh.vertices.push_back(xf * glm::vec4(p.x, p.y, p.z, 1.0f));

		if (src->HasNormals()) {
			const aiVector3D& n = src->mNormals[i];
			mesh.normals.push_back(glm::normalize(normalXf * glm::vec3(n.x, n.y, n.z)));
		}

		if (src->mTextureCoords[0])
			mesh.texCoords.push_back(glm::vec2(src->mTextureCoords[0][i].x, src->mTextureCoords[0][i].y));
		else
			mesh.texCoords.push_back(glm::vec2(0.0f));
	}

	// 2. 인덱스 (Triangulate 후에도 남는 점/선 면은 건너뜀)
	for (unsigned f = 0; f < src->mNumFaces; f++) {
		const aiFace& face = src->mFaces[f];
		if (face.mNumIndices != 3)
			continue;
		mesh.indices.insert(mesh.indices.end(), face.mIndices, face.mIndices + 3);
	}

	// 3. 재질: Kd + diffuse 텍스처 (map_Kd는 파일명만 떼서 모델 폴더에 붙임)
	const aiMaterial* mat = scene->mMaterials[src->mMaterialIndex];
	aiColor3D kd;
	if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, kd) == AI_SUCCESS)
		mesh.segColor = glm::vec3(kd.r, kd.g, kd.b);

	aiString texFile;
	if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texFile) == AI_SUCCESS) {
		std::string file = texFile.C_Str();
		file = file.substr(file.find_last_of("/\\") + 1);
		mesh.texture = loadTexture((dir + "/" + file).c_str());
	}

	out.push_back(std::move(mesh));
}

static void processNode(const aiNode* node, const aiScene* scene, const glm::mat4& parentXf,
	const std::string& dir, std::vector<TriMesh>& out)
{
	glm::mat4 xf = parentXf * toGlm(node->mTransformation);

	for (unsigned i = 0; i < node->mNumMeshes; i++)
		processMesh(scene->mMeshes[node->mMeshes[i]], scene, xf, dir, out);

	for (unsigned i = 0; i < node->mNumChildren; i++)
		processNode(node->mChildren[i], scene, xf, dir, out);
}

bool Model::load(const std::string& path)
{
	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(path,
		aiProcess_Triangulate | aiProcess_GenSmoothNormals |
		aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices);

	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
		std::cerr << "Model::load failed: " << path << "\n  " << importer.GetErrorString() << "\n";
		return false;
	}

	size_t slash = path.find_last_of("/\\");
	std::string dir = (slash == std::string::npos) ? "." : path.substr(0, slash);

	meshes.clear();
	processNode(scene->mRootNode, scene, glm::mat4(1.0f), dir, meshes);
	if (meshes.empty()) {
		std::cerr << "Model::load: no meshes in " << path << "\n";
		return false;
	}

	// 모델 전체 bbox (메쉬별로 정규화하면 머리/몸통 파츠가 따로 놀게 됨)
	bboxMin = glm::vec3(FLT_MAX);
	bboxMax = glm::vec3(-FLT_MAX);
	for (const TriMesh& m : meshes)
		for (const glm::vec4& v : m.vertices) {
			bboxMin = glm::min(bboxMin, glm::vec3(v));
			bboxMax = glm::max(bboxMax, glm::vec3(v));
		}

	// 정규화를 정점에 직접 적용: 가장 긴 변 = 1, x/z 중심 = 0, 바닥 y = 0
	// → transform은 배치만 담당, BVH도 같은 로컬 좌표를 그대로 사용
	glm::vec3 size = bboxMax - bboxMin;
	float maxSide = glm::max(size.x, glm::max(size.y, size.z));
	float s = (maxSide > 0.0f) ? 1.0f / maxSide : 1.0f;
	glm::vec3 offset((bboxMin.x + bboxMax.x) * 0.5f, bboxMin.y, (bboxMin.z + bboxMax.z) * 0.5f);

	for (TriMesh& m : meshes) {
		for (glm::vec4& v : m.vertices)
			v = glm::vec4((glm::vec3(v) - offset) * s, 1.0f); // 균등 스케일이라 법선은 그대로
		m.buildBoundingBox();
		m.initGL(); // 4. GPU 업로드
	}
	bboxMin = (bboxMin - offset) * s;
	bboxMax = (bboxMax - offset) * s;

	std::cout << "Model loaded: " << path << " (" << meshes.size() << " meshes)\n";
	return true;
}


void Model::draw(const ShaderProgram& shader)
{
	for (TriMesh& m : meshes) {
		m.modelTransform = transform;
		m.render(shader);
	}
}
