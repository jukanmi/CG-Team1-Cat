// [역할] UI: ImGui 패널로 조명·렌더 모드·선택한 동물 정보를 조작/표시한다

#include "UI.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/gtc/quaternion.hpp>

#include <fstream>

namespace UI {

bool init(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    // 한글 표시용 폰트 (Windows 기본 맑은 고딕). 없으면 기본 폰트
    const char* kFont = "C:/Windows/Fonts/malgun.ttf";
    if (std::ifstream(kFont).good()) {
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontFromFileTTF(kFont, 18.0f, nullptr, io.Fonts->GetGlyphRangesKorean());
    }
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) return false; // true: 기존 GLFW 콜백 체이닝
    return ImGui_ImplOpenGL3_Init("#version 330");
}

void shutdown()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void beginFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool wantsMouse()
{
    return ImGui::GetIO().WantCaptureMouse;
}

static void lightSection(Scene& scene)
{
    if (!ImGui::CollapsingHeader("조명", ImGuiTreeNodeFlags_DefaultOpen)) return;
    DirLight& L = scene.light;
    ImGui::Checkbox("조명 켜기", &L.on);
    ImGui::BeginDisabled(!L.on);
    ImGui::ColorEdit3("색상", &L.color.x);
    ImGui::SliderFloat("세기", &L.intensity, 0.0f, 3.0f, "%.2f");
    ImGui::Checkbox("그림자", &L.shadow);
    ImGui::EndDisabled();
}

static void renderSection(Scene& scene)
{
    if (!ImGui::CollapsingHeader("렌더링 모드", ImGuiTreeNodeFlags_DefaultOpen)) return;
    int mode = scene.wireframe ? 1 : 0;
    ImGui::RadioButton("Solid", &mode, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Wireframe", &mode, 1);
    scene.wireframe = (mode == 1);
}

// 선택한 동물의 이동/회전. 회전은 "처음 배치 대비 추가분(도)"을 동물별로 보관
static void animalSection(Scene& scene, ArcballCamera& arcball)
{
    if (!ImGui::CollapsingHeader("선택한 동물", ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (scene.selected < 0 || scene.selected >= (int)scene.animals.size()) {
        ImGui::TextDisabled("동물을 클릭해 선택하세요");
        return;
    }
    Animal& a = scene.animals[scene.selected];

    static std::vector<glm::vec3> euler; // 동물별 누적 오일러 각(도)
    if (euler.size() != scene.animals.size()) euler.assign(scene.animals.size(), glm::vec3(0.0f));
    glm::vec3& e = euler[scene.selected];

    ImGui::Text("%s", a.name.c_str());
    ImGui::TextWrapped("%s", a.info.c_str());
    ImGui::Separator();

    glm::vec3 pos = a.position;
    if (ImGui::DragFloat3("위치", &pos.x, 0.02f))
        arcball.move(a, pos - a.position);

    glm::vec3 prev = e;
    if (ImGui::DragFloat3("회전(도)", &e.x, 0.5f)) {
        glm::quat qNew = glm::quat(glm::radians(e));
        glm::quat qOld = glm::quat(glm::radians(prev));
        arcball.rotateBy(a, qNew * glm::inverse(qOld));
    }
    ImGui::TextDisabled("휠: 확대/축소 · ESC: 선택 해제");
}

void drawPanels(Scene& scene, ArcballCamera& arcball)
{
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320, 0), ImGuiCond_FirstUseEver);
    ImGui::Begin("Museum");
    lightSection(scene);
    renderSection(scene);
    animalSection(scene, arcball);
    ImGui::Separator();
    ImGui::TextDisabled("Tab: 마우스 커서 / 1인칭 전환");
    ImGui::End();
}

} // namespace UI
