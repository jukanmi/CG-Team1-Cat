// [역할] Picking: 마우스 클릭 위치의 동물을 찾아 선택한다

#include "Picking.h"

// Picking.h 선언의 구현

int pickAnimal(const glm::vec2& mousePos, const glm::ivec2& screenSize, const glm::mat4& view, const glm::mat4& proj, const std::vector<Animal>& animals)
{
	return -1; // TODO: 구현 필요 충돌시 animals의 인덱스 반환, 없으면 -1 반환
}
