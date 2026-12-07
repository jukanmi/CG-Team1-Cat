// [역할] Model: Assimp로 OBJ 모델 파일을 읽어 TriMesh 묶음으로 만든다


#include "Model.h"
#include "Texture.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <glm/gtc/type_ptr.hpp>

#include <cfloat>
#include <cmath>
#include <iostream>
#include <unordered_map>
#include "Scene.h"

// Assimp 행렬은 row-major, glm은 column-major
static glm::mat4 toGlm(const aiMatrix4x4& m)
{
	return glm::transpose(glm::make_mat4(&m.a1));
}

// 키프레임 배열에서 t가 속한 구간 [i, i+1]의 i
template <class Key>
static unsigned keyIndex(const Key* keys, unsigned n, double t)
{
	for (unsigned i = 0; i + 1 < n; i++)
		if (t < keys[i + 1].mTime)
			return i;
	return n - 1;
}

template <class Key>
static float keyFactor(const Key* keys, unsigned n, unsigned i, double t)
{
	if (i + 1 >= n)
		return 0.0f;
	double span = keys[i + 1].mTime - keys[i].mTime;
	return span > 0.0 ? (float)glm::clamp((t - keys[i].mTime) / span, 0.0, 1.0) : 0.0f;
}

// 채널 하나를 tick 시점으로 보간한 로컬 변환 (T * R * S)
static glm::mat4 sampleChannel(const aiNodeAnim* ch, double tick)
{
	unsigned i = keyIndex(ch->mPositionKeys, ch->mNumPositionKeys, tick);
	float f = keyFactor(ch->mPositionKeys, ch->mNumPositionKeys, i, tick);
	const aiVector3D& p0 = ch->mPositionKeys[i].mValue;
	const aiVector3D& p1 = ch->mPositionKeys[glm::min(i + 1, ch->mNumPositionKeys - 1)].mValue;
	glm::vec3 T = glm::mix(glm::vec3(p0.x, p0.y, p0.z), glm::vec3(p1.x, p1.y, p1.z), f);

	i = keyIndex(ch->mRotationKeys, ch->mNumRotationKeys, tick);
	f = keyFactor(ch->mRotationKeys, ch->mNumRotationKeys, i, tick);
	aiQuaternion q;
	aiQuaternion::Interpolate(q, ch->mRotationKeys[i].mValue,
		ch->mRotationKeys[glm::min(i + 1, ch->mNumRotationKeys - 1)].mValue, f);
	glm::quat R(q.w, q.x, q.y, q.z);

	i = keyIndex(ch->mScalingKeys, ch->mNumScalingKeys, tick);
	f = keyFactor(ch->mScalingKeys, ch->mNumScalingKeys, i, tick);
	const aiVector3D& s0 = ch->mScalingKeys[i].mValue;
	const aiVector3D& s1 = ch->mScalingKeys[glm::min(i + 1, ch->mNumScalingKeys - 1)].mValue;
	glm::vec3 S = glm::mix(glm::vec3(s0.x, s0.y, s0.z), glm::vec3(s1.x, s1.y, s1.z), f);

	return glm::translate(glm::mat4(1.0f), T) * glm::mat4_cast(R) * glm::scale(glm::mat4(1.0f), S);
}

// 노드 트리를 돌며 이름 → 전역 변환. anim이 nullptr이면 기본(바인드) 포즈
// ponytail: 노드마다 채널을 선형 탐색 (채널 ~30개라 충분). 느려지면 이름→채널 맵을 load 때 만들 것
static void computeGlobals(const aiNode* node, const aiAnimation* anim, double tick,
	const glm::mat4& parent, std::unordered_map<std::string, glm::mat4>& out)
{
	glm::mat4 local = toGlm(node->mTransformation);
	if (anim)
		for (unsigned c = 0; c < anim->mNumChannels; c++)
			if (anim->mChannels[c]->mNodeName == node->mName) {
				local = sampleChannel(anim->mChannels[c], tick);
				break;
			}
	glm::mat4 g = parent * local;
	out[node->mName.C_Str()] = g;
	for (unsigned i = 0; i < node->mNumChildren; i++)
		computeGlobals(node->mChildren[i], anim, tick, g, out);
}

// 선형 블렌드 스키닝: 정점마다 가중치 합 행렬로 위치·법선 변환 (정규화 전 원래 좌표)
static void skinMesh(const SkinData& sk, const std::unordered_map<std::string, glm::mat4>& globals,
	std::vector<glm::vec4>& outPos, std::vector<glm::vec3>& outNrm)
{
	std::vector<glm::mat4> boneXf(sk.bones.size());
	for (size_t b = 0; b < sk.bones.size(); b++) {
		auto it = globals.find(sk.bones[b]);
		boneXf[b] = (it != globals.end() ? it->second : glm::mat4(1.0f)) * sk.offsets[b];
	}

	outPos.resize(sk.pos.size());
	outNrm.resize(sk.pos.size());
	for (size_t v = 0; v < sk.pos.size(); v++) {
		const glm::vec4& w = sk.weights[v];
		float sum = w.x + w.y + w.z + w.w;
		glm::mat4 M = sk.nodeXf;
		if (sum > 0.0f) {
			M = glm::mat4(0.0f);
			for (int k = 0; k < 4; k++)
				if (w[k] > 0.0f)
					M += boneXf[sk.ids[v][k]] * (w[k] / sum);
		}
		outPos[v] = M * glm::vec4(sk.pos[v], 1.0f);
		outNrm[v] = glm::normalize(glm::mat3(M) * sk.nrm[v]); // 균등 스케일 가정
	}
}

// aiMesh 하나 → TriMesh 하나. 노드 변환(xf)을 정점에 미리 곱해 모든 파츠를 같은 좌표계로 맞춘다
// 본이 있으면 스키닝 데이터도 skin에 채움 (정점은 load에서 바인드 포즈로 다시 계산)
static void processMesh(const aiMesh* src, const aiScene* scene, const glm::mat4& xf,
	const std::string& dir, std::vector<TriMesh>& out, std::vector<SkinData>& skins)
{
	TriMesh mesh;
	SkinData skin;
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
		// FBX 내장 텍스처 (압축 이미지, mHeight == 0). 비압축 raw 내장은 미지원
		if (const aiTexture* emb = scene->GetEmbeddedTexture(texFile.C_Str())) {
			if (emb->mHeight == 0)
				mesh.texture = loadTextureFromMemory((const unsigned char*)emb->pcData, (int)emb->mWidth);
		}
		else {
			std::string file = texFile.C_Str();
			file = file.substr(file.find_last_of("/\\") + 1);
			mesh.texture = loadTexture((dir + "/" + file).c_str());
		}
	}

	// 4. 스키닝 데이터 (본이 있을 때만)
	if (src->HasBones()) {
		skin.nodeXf = xf;
		skin.ids.assign(src->mNumVertices, glm::ivec4(0));
		skin.weights.assign(src->mNumVertices, glm::vec4(0.0f));
		for (unsigned i = 0; i < src->mNumVertices; i++) {
			const aiVector3D& p = src->mVertices[i];
			skin.pos.push_back(glm::vec3(p.x, p.y, p.z));
			const aiVector3D n = src->HasNormals() ? src->mNormals[i] : aiVector3D(0, 1, 0);
			skin.nrm.push_back(glm::vec3(n.x, n.y, n.z));
		}
		for (unsigned b = 0; b < src->mNumBones; b++) {
			const aiBone* bone = src->mBones[b];
			skin.bones.push_back(bone->mName.C_Str());
			skin.offsets.push_back(toGlm(bone->mOffsetMatrix));
			for (unsigned k = 0; k < bone->mNumWeights; k++) {
				const aiVertexWeight& vw = bone->mWeights[k];
				glm::vec4& w = skin.weights[vw.mVertexId];
				for (int slot = 0; slot < 4; slot++)
					if (w[slot] == 0.0f) {
						w[slot] = vw.mWeight;
						skin.ids[vw.mVertexId][slot] = (int)b;
						break;
					}
			}
		}
	}

	out.push_back(std::move(mesh));
	skins.push_back(std::move(skin));
}

static void processNode(const aiNode* node, const aiScene* scene, const glm::mat4& parentXf,
	const std::string& dir, std::vector<TriMesh>& out, std::vector<SkinData>& skins)
{
	glm::mat4 xf = parentXf * toGlm(node->mTransformation);

	for (unsigned i = 0; i < node->mNumMeshes; i++)
		processMesh(scene->mMeshes[node->mMeshes[i]], scene, xf, dir, out, skins);

	for (unsigned i = 0; i < node->mNumChildren; i++)
		processNode(node->mChildren[i], scene, xf, dir, out, skins);
}

bool Model::load(const std::string& path)
{
	auto imp = std::make_shared<Assimp::Importer>();
	const aiScene* scene = imp->ReadFile(path,
		aiProcess_Triangulate | aiProcess_GenSmoothNormals |
		aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights);

	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
		std::cerr << "Model::load failed: " << path << "\n  " << imp->GetErrorString() << "\n";
		return false;
	}

	size_t slash = path.find_last_of("/\\");
	std::string dir = (slash == std::string::npos) ? "." : path.substr(0, slash);

	meshes.clear();
	skins.clear();
	importer.reset();
	animIndex = -1;
	processNode(scene->mRootNode, scene, glm::mat4(1.0f), dir, meshes, skins);
	if (meshes.empty()) {
		std::cerr << "Model::load: no meshes in " << path << "\n";
		return false;
	}

	// 스킨드 메쉬: 정점을 바인드 포즈 스키닝 결과로 (애니메이션 때와 같은 좌표계 → 정규화·BVH 기준)
	bool skinned = false;
	for (const SkinData& sk : skins)
		skinned |= !sk.bones.empty();
	if (skinned) {
		std::unordered_map<std::string, glm::mat4> globals;
		computeGlobals(scene->mRootNode, nullptr, 0.0, glm::mat4(1.0f), globals);
		for (size_t i = 0; i < meshes.size(); i++)
			if (!skins[i].bones.empty())
				skinMesh(skins[i], globals, meshes[i].vertices, meshes[i].normals);

		// 재생할 클립: 이름에 Idle 들어간 것, 없으면 첫 번째
		animIndex = scene->mNumAnimations > 0 ? 0 : -1;
		for (unsigned a = 0; a < scene->mNumAnimations; a++)
			if (std::string(scene->mAnimations[a]->mName.C_Str()).find("Idle") != std::string::npos) {
				animIndex = (int)a;
				break;
			}
		importer = imp; // 노드 트리·애니메이션을 animate()에서 계속 씀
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
	normOffset = offset;
	normScale = s;

	std::cout << "Model loaded: " << path << " (" << meshes.size() << " meshes";
	if (animIndex >= 0)
		std::cout << ", anim '" << scene->mAnimations[animIndex]->mName.C_Str() << "'";
	std::cout << ")\n";
	return true;
}


void Model::draw(const ShaderProgram& shader)
{
	for (TriMesh& m : meshes) {
		m.modelTransform = transform;
		m.render(shader);
	}
}

void Model::animate(float seconds)
{
	if (!importer || animIndex < 0)
		return;
	const aiScene* scene = importer->GetScene();
	const aiAnimation* anim = scene->mAnimations[animIndex];
	double tps = anim->mTicksPerSecond > 0.0 ? anim->mTicksPerSecond : 25.0;
	double tick = anim->mDuration > 0.0 ? std::fmod(seconds * tps, anim->mDuration) : 0.0;

	std::unordered_map<std::string, glm::mat4> globals;
	computeGlobals(scene->mRootNode, anim, tick, glm::mat4(1.0f), globals);

	// ponytail: CPU 스키닝 + 매 프레임 VBO 업로드 (동물 5마리 x 정점 ~1.5k라 충분). 많아지면 셰이더 스키닝으로
	std::vector<glm::vec4> pos;
	std::vector<glm::vec3> nrm;
	for (size_t i = 0; i < meshes.size(); i++) {
		if (skins[i].bones.empty())
			continue;
		skinMesh(skins[i], globals, pos, nrm);
		for (glm::vec4& v : pos)
			v = glm::vec4((glm::vec3(v) - normOffset) * normScale, 1.0f);

		// VBO 레이아웃 [positions vec4][normals vec3]... (TriMesh::initGL). mesh.vertices는 안 건드림 → BVH 그대로
		glBindBuffer(GL_ARRAY_BUFFER, meshes[i].vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(glm::vec4) * pos.size(), pos.data());
		glBufferSubData(GL_ARRAY_BUFFER, sizeof(glm::vec4) * pos.size(), sizeof(glm::vec3) * nrm.size(), nrm.data());
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}
