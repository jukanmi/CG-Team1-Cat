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

    glm::vec3 toSun = -glm::normalize(L.dir);
    float elev = glm::degrees(asinf(glm::clamp(toSun.y, -1.0f, 1.0f)));
    float azim = glm::degrees(atan2f(toSun.z, toSun.x));
    bool changed = ImGui::SliderFloat("빛 방위각", &azim, -180.0f, 180.0f, "%.0f°");
    changed |= ImGui::SliderFloat("빛 고도", &elev, 5.0f, 90.0f, "%.0f°");
    if (changed) {
        float e = glm::radians(elev), a = glm::radians(azim);
        L.dir = -glm::vec3(cosf(e) * cosf(a), sinf(e), cosf(e) * sinf(a));
    }

    ImGui::Checkbox("그림자", &L.shadow);
    ImGui::EndDisabled();
}

static void skySection(Scene& scene)
{
    if (!ImGui::CollapsingHeader("하늘", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::ColorEdit3("지평선 색", &scene.skyHorizon.x);
    ImGui::ColorEdit3("꼭대기 색", &scene.skyZenith.x);
}

static void cameraSection(FirstPersonCamera& camera)
{
    if (!ImGui::CollapsingHeader("카메라", ImGuiTreeNodeFlags_DefaultOpen)) return;
    bool fly = camera.isFlying();
    if (ImGui::Checkbox("비행 모드 (F)", &fly))
        camera.setFlying(fly);
    ImGui::BeginDisabled(!fly);
    ImGui::SliderFloat("비행 속도 배율", &camera.flySpeed, 0.5f, 5.0f, "%.1f");
    ImGui::EndDisabled();
    ImGui::TextDisabled("Space: 위 · Ctrl: 아래 · Shift: 빠르게");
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

    ImGui::Text("%s", a.name.c_str());
    ImGui::TextWrapped("%s", a.info.c_str());
    ImGui::Separator();

    glm::vec3 pos = a.position;
    if (ImGui::DragFloat3("위치", &pos.x, 0.02f))
        arcball.move(a, pos - a.position);

    ImGui::TextDisabled("동물 드래그: 회전 · 휠: 확대/축소 · ESC: 선택 해제");
}

// 풀밭 관련 UI. 바람 방향, 세기, 풀잎 색깔, LOD
static void grassSection(Scene& scene)
{
    if (!ImGui::CollapsingHeader("풀밭")) return;
    Grass& g = scene.grass;
    ImGui::SliderAngle("바람 방향", &g.windAngle);
    ImGui::SliderFloat("바람 빠르기", &g.windSpeed, 0.0f, 10.0f);
    ImGui::SliderFloat("바람 파장 길이", &g.windWaveLength, 0.5f, 10.0f);
    ImGui::SliderFloat("바람 세기", &g.windStrength, 0.0f, MAX_WIND_STRENGTH);
    ImGui::ColorEdit3("풀 색", &g.grassColor.x);
    ImGui::SliderFloat("LOD 시작 거리", &g.lodNear, 0.0f, 15.0f);
    ImGui::SliderFloat("LOD 최대 거리", &g.lodFar, 16.0f, 40.0f);
    ImGui::SliderFloat("LOD 최소 비율", &g.lodMinRatio, 0.0f, 1.0f);
    ImGui::Text("청크 %d / 풀잎 %d", g.drawChunks, g.drawBlades);
}

void drawPanels(Scene& scene, ArcballCamera& arcball, FirstPersonCamera& camera)
{
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320, 0), ImGuiCond_FirstUseEver);
    ImGui::Begin("Museum");
    lightSection(scene);
    skySection(scene);
    //cameraSection(camera);
    renderSection(scene);
    animalSection(scene, arcball);
    grassSection(scene);
    ImGui::Separator();
    ImGui::TextDisabled("Tab: 마우스 커서 / 1인칭 전환");
    ImGui::End();
}

} // namespace UI
