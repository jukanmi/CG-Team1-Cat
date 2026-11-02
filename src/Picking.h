#pragma once

#include <Model.h>

// [역할] Picking: 마우스 클릭 위치의 동물을 찾아 선택한다
// 마우스 클릭으로 동물 선택
// - 화면 좌표 → 월드 레이 변환 (inverse(proj * view))
// - 각 동물 BVH::raycast로 가장 가까운 교차 동물 반환
// - 선택 결과를 Scene에 전달 → 하이라이트 / ArcballCamera로 회전·확대

int pickAnimal(const glm::vec2& mousePos, const glm::ivec2& screenSize, const glm::mat4& view, const glm::mat4& proj, const std::vector<Animal>& animals); // 맞은 동물 인덱스, 없으면 -1
