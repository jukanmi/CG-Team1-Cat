#pragma once

// [역할] ShadowMap: 광원 시점 깊이 맵을 만들어 그림자를 표현한다
// 섀도 매핑
// - 깊이 텍스처 FBO 생성 (예: 2048x2048)
// - 1패스: 광원 시점(lightSpaceMatrix)에서 depth 셰이더로 씬 렌더
// - 2패스: phong 셰이더에 shadowMap 텍스처 + lightSpaceMatrix 전달
// - 방향광 → glm::ortho 투영 사용
