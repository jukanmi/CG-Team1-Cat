#pragma once

// [역할] UI: ImGui 패널로 조명·렌더 모드·선택한 동물 정보를 조작/표시한다
// ImGui 패널
// - 초기화/종료: ImGui_ImplGlfw_InitForOpenGL, ImGui_ImplOpenGL3_Init("#version 330")
// - 조명 on/off, 색상, 세기 조절
// - Solid / Wireframe 전환 (glPolygonMode)
// - 선택한 동물 정보 표시 (이름, 설명)
// - ImGui가 마우스를 쓰는 중이면(io.WantCaptureMouse) 카메라/피킹 입력 무시
