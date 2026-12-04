// [역할] Grass: 풀잎 메쉬를 절차적으로 만들고 인스턴싱으로 수천 개를 그린다

#include "Grass.h"

// Grass.h 선언의 구현

bool Grass::generate(const GrassParams& p)
{
	float segmentLength = 1.0f / p.segments;
	// 풀잎 bladeCount만큼 만들기
	for (int j = 0; j < p.bladeCount; j++)
	{
		// minH ~ maxH 사이로 풀잎 높이
		float h = p.minH + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * (p.maxH - p.minH);
		// 0 ~ h * maxLean 사이로 휘는 정도 정하기
		float lean = static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * h * p.maxLean;
		// p0 ~ p2: 2차 베지에곡선 컨트롤포인트 밑둥 ~ 풀잎끝
		glm::vec4 p0 = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
		glm::vec4 p1 = glm::vec4(0.0f, h * 0.7f, lean * 0.6f, 1.0f);
		glm::vec4 p3 = glm::vec4(0.0f, h * 0.95f, lean, 1.0f);
		// 중간점 C(t)를 segments개 만큼 만들기
		for (int i = 0; i <= p.segments; i++)
		{
			float t1 = segmentLength * i;
			float t2 = t1 * t1;
		}
	}
	mesh.segColor = glm::vec3(0.35f, 0.55f, 0.25f);
	return true;
}

void Grass::draw(const ShaderProgram& shader)
{

}
