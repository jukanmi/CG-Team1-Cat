#pragma once

// [역할] Scene: 바닥·전시대·동물·조명을 배치하고 한꺼번에 그린다
// 씬 구성 및 렌더링
// - 바닥(Primitives::createPlaneMesh), 전시대(createBoxMesh), 동물 Model 5개 배치
// - 방향광 파라미터(방향, 색상, 세기, on/off) 보관 → UI에서 수정
// - Scene::draw(ShaderProgram&): 조명 uniform 설정 후 모든 오브젝트 렌더
// - 선택된 동물 인덱스 보관 (Picking 결과), 하이라이트 표시
