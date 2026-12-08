#pragma once

// [역할] UI: ImGui 패널로 조명·렌더 모드·선택한 동물 정보를 조작/표시한다
// - UI::init(window) / shutdown(): ImGui 초기화·종료 (init은 콜백 등록 뒤에 호출, 기존 콜백은 ImGui가 체이닝)
// - UI::beginFrame() → UI::drawPanels(...) → UI::endFrame(): 프레임마다 호출
// - UI::wantsMouse(): ImGui가 마우스를 쓰는 중이면 true → 카메라/피킹 입력 무시
// - 선택한 동물: 이동(position) 슬라이더. 회전은 화면 드래그(arcball, main.cpp). 조명·Wireframe 패널은 C가 drawPanels에 추가

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "ArcballCamera.h"
#include "Scene.h"
#include "FirstPersonCamera.h"

namespace UI {

bool init(GLFWwindow* window);
void shutdown();
void beginFrame();
void drawPanels(Scene& scene, ArcballCamera& arcball, FirstPersonCamera& camera);
void endFrame();
bool wantsMouse();

} // namespace UI
