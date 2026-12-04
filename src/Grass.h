#pragma once

// [역할] Grass: 풀잎을 절차적으로 수천개 만들어 풀밭 하나를 만들어냄
// 절차적 풀밭
// >> 현수: 풀잎마다 TriMesh -> drawcall 성능 이슈 우려되어 TriMesh 하나로 모든 풀잎으로 변경

#include <Geometry.h>

/*
 *GrassParams: 풀밭을 만들 때 쓸 설정값

 * planeWidth, planeDepth: 풀밭 가로세로 길이(= Scene.cpp의 FLOOR_SIZE 정사각형과 맞추기)
 * bladeCount: 풀밭의 풀잎 개수
 * bladeBaseWidth, segments: 풀잎 밑동 폭, 베지에곡선을 몇등분할지
 * minH, maxH: 풀잎 높이 범위
 * maxLean: 풀잎 끝이 휘는 정도
 * seed: 난수 시드
 */
struct GrassParams
{
	float planeWidth = 40.0f;
	float planeDepth = 40.0f;
	int bladeCount = 20000;
	float bladeBaseWidth = 0.03f;
	int segments = 6;
	float minH = 0.15f;
	float maxH = 0.4f;
	float maxLean = 0.45f;
	unsigned seed = 42;
};

// Grass: 풀밭 메쉬
// - generate() / draw(): Scene에서 호출될 함수
// >> + addBlade() 추가
// - 모든 풀잎을 TriMesh 하나에 합쳐 glDrawElements 1번(phong 셰이더)
// - 바람 흔들림은 셰이더에서 time uniform으로(예정)
// - 풀잎 하나를 코드로 생성 (중심에 베지에곡선 후 폭 조절로 끝으로 갈수록 가늘어지는 풀잎)
// - 수천 개 위치/회전/높이/휘는정도를 격자에 맞춰 랜덤 생성
class Grass
{
public:
	TriMesh mesh;
	bool generate(const GrassParams& params);
	void draw(const ShaderProgram& shader);
private:
	void addBlade(const glm::mat4& model, float baseWidth, float h, float lean, int segments);
};
