// [역할] main: 프로그램 진입점. 창/GL 초기화, 메인 루프, GLFW 입력 콜백을 각 모듈로 연결한다

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <string>
#include <vector>

#include "Config.h"
#include "FirstPersonCamera.h"
#include "ShaderProgram.h"
#include "Scene.h"
#include "ArcballCamera.h"
#include "UI.h"
#include <imgui.h>
#include "ShadowMap.h"
#include "Reflection.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void keyboard_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void setCursorFree(GLFWwindow *window, bool free);

// Camera object for viewing
// 현수: FirstPersonCamera 도입
FirstPersonCamera camera;
ShaderProgram shader;
ShaderProgram depthShader;
ShadowMap shadowMap;
ShaderProgram waterShader;
ShaderProgram skyShader;
GLuint skyVAO = 0;
Reflection reflection;
Scene scene;
ArcballCamera arcball; // 선택한 동물 이동/회전 (ImGui에서 호출)
bool cursorFree = false; // true: 커서 해제(선택 모드), false: 1인칭 잠금
bool rotating = false;   // 선택 모드에서 동물 위 좌클릭 드래그 중 → arcball 회전
glm::vec2 lastMouse;     // 회전 드래그 직전 커서 위치

// dt 계산용
GLfloat dt = 0.0f;
GLfloat prevFrame = 0.0f;

// 마우스 지난 커서 위치
double prevXPos;
double prevYPos;

bool init()
{
    if (!shader.initShader("shaders/phong.vert", "shaders/phong.frag"))
        return false;
    if (!depthShader.initShader("shaders/depth.vert", "shaders/depth.frag"))
        return false;
    if (!waterShader.initShader("shaders/water.vert", "shaders/water.frag"))
        return false;
    if (!skyShader.initShader("shaders/sky.vert", "shaders/sky.frag"))
        return false;
    glGenVertexArrays(1, &skyVAO);
    if (!shadowMap.init(2048))
        return false;
    if (!scene.init())
        return false;

    arcball.animalBVH = &scene.animalBVH;

    camera = FirstPersonCamera();
    camera.setPosition(scene.spawnPos); // 다리 위에서 시작
    camera.aspect = (GLfloat)SCR_WIDTH / (GLfloat)SCR_HEIGHT;
    camera.zFar = 100.0f; // 바닥 40x40이 잘리지 않게
    camera.collisionBVH = &scene.animalBVH; // 동물과 닿으면 이동 취소 (camera 재생성 뒤에 넣어야 함)
    arcball.player = &camera;               // 동물 조작 중 플레이어와 겹치면 취소

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.5f, 0.7f, 0.9f, 1.0f);
    return true;
}

void renderShadowMap()
{
    glm::vec3 casterMin, casterMax, sceneMin, sceneMax;
    scene.computeBounds(casterMin, casterMax, sceneMin, sceneMax);
    shadowMap.update(scene.light.dir, casterMin, casterMax, sceneMin, sceneMax);

    depthShader.use();
    depthShader.setMat4("lightSpaceMatrix", shadowMap.lightSpaceMatrix);
    shadowMap.beginPass();
    scene.draw(depthShader);
    shadowMap.endPass(SCR_WIDTH, SCR_HEIGHT);
}

void drawSky(const glm::mat4& viewMat)
{
    glm::mat4 viewRot = glm::mat4(glm::mat3(viewMat));
    skyShader.use();
    skyShader.setMat4("invViewProj", glm::inverse(camera.getProjMatrix() * viewRot));
    skyShader.setVec3("lightDir", scene.light.dir);
    skyShader.setVec3("lightColor", scene.light.color);
    skyShader.setFloat("lightIntensity", scene.light.intensity);
    skyShader.setInt("lightOn", scene.light.on);
    skyShader.setVec3("horizonColor", scene.skyHorizon);
    skyShader.setVec3("zenithColor", scene.skyZenith);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glBindVertexArray(skyVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void display()
{
    glm::mat4 view = camera.getViewMatrix();

    if (scene.light.on && scene.light.shadow)
        renderShadowMap();

    shader.use();
    shader.setViewMat(view);
    shader.setProjMat(camera.getProjMatrix());
    shader.setVec3("viewPos", glm::vec3(glm::inverse(view)[3]));
    shader.setMat4("lightSpaceMatrix", shadowMap.lightSpaceMatrix);
    shadowMap.bind(1);
    shader.setInt("shadowMap", 1);
    // 반사 패스: 수면(y=WATER_Y) 기준으로 뒤집은 카메라로 동물만 그림
    const float WATER_Y = 0.02f;
    bool refl = reflection.resize(SCR_WIDTH, SCR_HEIGHT);
    if (refl) {
        glm::mat4 rv = view * Reflection::mirror(WATER_Y);
        shader.setViewMat(rv);
        shader.setVec3("viewPos", glm::vec3(glm::inverse(rv)[3]));
        reflection.begin();
        scene.drawAnimals(shader);
        reflection.end(SCR_WIDTH, SCR_HEIGHT);
        shader.setViewMat(view);
        shader.setVec3("viewPos", glm::vec3(glm::inverse(view)[3]));
    }

    drawSky(view);
    shader.use();
    if (scene.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    scene.draw(shader);

    // 강
    waterShader.use();
    waterShader.setViewMat(view);
    waterShader.setProjMat(camera.getProjMatrix());
    waterShader.setVec3("viewPos", glm::vec3(glm::inverse(view)[3]));
    waterShader.setVec3("lightDir", scene.light.dir);
    waterShader.setVec3("lightColor", scene.light.color);
    waterShader.setFloat("lightIntensity", scene.light.intensity);
    waterShader.setInt("lightOn", scene.light.on);
    reflection.bind(2);
    waterShader.setInt("reflTex", 2);
    scene.drawRiver(waterShader);
    shader.use();
    scene.grass.draw(view, camera.getProjMatrix(), glm::vec3(glm::inverse(view)[3]),
        shadowMap.lightSpaceMatrix, scene.light, (float)glfwGetTime());
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

int main(int argc, char **argv)
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          WINDOW_TITLE, NULL, NULL);

    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwGetFramebufferSize(window, &SCR_WIDTH, &SCR_HEIGHT);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, keyboard_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    if (!init()) {
        return -1;
    }
    UI::init(window); // 콜백 등록 뒤에 호출 (기존 콜백 체이닝)

    // 루프 시작 전 prevFrame 값 세팅
    prevFrame = static_cast<GLfloat>(glfwGetTime());

    // 루프 시작 전 마우스 커서 잠그기
    // 키보드 콜백에 잠금 해제 넣기 나중에 동물 클릭 같은거 해야됨
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // 루프 시작 전 마우스 커서 위치 세팅
    glfwGetCursorPos(window, &prevXPos, &prevYPos);

    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 매 프레임 dt 구하기
        GLfloat curFrame = static_cast<GLfloat>(glfwGetTime());
        dt = curFrame - prevFrame;
        prevFrame = curFrame;

        // 카메라 키보드 입력 처리
        camera.processKeyboard(window, dt);

        // 카메라 마우스 입력 처리 (커서 해제 중에는 시점 고정)
        if (!cursorFree)
            camera.processMouse(window, prevXPos, prevYPos);

        // 커서 위치 갱신
        glfwGetCursorPos(window, &prevXPos, &prevYPos);

        // 동물 애니메이션 (마리마다 위상을 엇갈려 동시에 움직이지 않게)
        // 화면 밖 동물은 건너뜀.
        // 시야 안이면 거리에 따라 갱신 주기 1~4프레임 (풀 LOD와 같은 lodNear/lodFar)
        static unsigned frameIndex = 0;
        frameIndex++;
        glm::mat4 camView = camera.getViewMatrix();
        glm::vec3 camPos = glm::vec3(glm::inverse(camView)[3]);
        glm::vec4 planes[6];
        getPlanes(camera.getProjMatrix() * camView, planes);
        double PT0 = glfwGetTime();
        for (size_t i = 0; i < scene.animals.size(); i++) {
            Model& m = scene.animals[i].model;
            glm::vec3 lo, hi;
            worldAABB(m, m.transform, lo, hi);
            if (!canSeeAABB(planes, lo, hi))
                continue;
            float d = glm::distance(camPos, glm::clamp(camPos, lo, hi));
            float t = glm::clamp((d - scene.grass.lodNear) / (scene.grass.lodFar - scene.grass.lodNear), 0.0f, 1.0f);
            unsigned interval = 1 + (unsigned)(t * 3.0f);
            if (frameIndex % interval == i % interval) // 마리마다 갱신 프레임 엇갈림
                m.animate(curFrame + 1.7f * i);
        }
        double PT1 = glfwGetTime();
        display();
        glFinish();
        double PT2 = glfwGetTime();
        

        UI::beginFrame();
        UI::drawPanels(scene, arcball, camera);
        UI::endFrame();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    UI::shutdown();
    glfwTerminate();
    return 0;
}

// 커서 해제(선택 모드) / 잠금(1인칭) 전환. 해제=동물 조작, 잠금=선택 해제
void setCursorFree(GLFWwindow *window, bool free)
{
    cursorFree = free;
    rotating = false;
    glfwSetInputMode(window, GLFW_CURSOR, free ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    if (!free) scene.selected = -1;
    glfwGetCursorPos(window, &prevXPos, &prevYPos); // 복귀 시 시점 튐 방지
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
    camera.aspect = (GLfloat)width / (GLfloat)height;
    glViewport(0, 0, width, height);
}

void keyboard_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS && key == GLFW_KEY_ESCAPE) {
        if (cursorFree) setCursorFree(window, false); // 선택 해제 + 1인칭 복귀
        else glfwSetWindowShouldClose(window, true);
    }
    //if (action == GLFW_PRESS && key == GLFW_KEY_F && !ImGui::GetIO().WantCaptureKeyboard)
        //camera.setFlying(!camera.isFlying());
    if (action == GLFW_PRESS && key == GLFW_KEY_TAB)
        setCursorFree(window, !cursorFree);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    if (action == GLFW_RELEASE) { rotating = false; return; }
    if (action != GLFW_PRESS) return;
    if (UI::wantsMouse()) return; // ImGui 패널 조작 중이면 피킹 안 함

    int w, h;
    glfwGetWindowSize(window, &w, &h);

    // 잠금 중: 화면 중앙(조준점), 해제 중: 실제 커서 위치로 피킹
    glm::vec2 mouse(w * 0.5f, h * 0.5f);
    if (cursorFree) {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        mouse = glm::vec2((float)x, (float)y);
    }

    glm::vec3 origin, dir;
    if (!camera.screenToRay(mouse, glm::ivec2(w, h), origin, dir)) return;

    int hit = scene.pick(origin, dir);
    if (hit >= 0) {
        scene.selected = hit;
        if (cursorFree) { rotating = true; lastMouse = mouse; } // 선택 모드에서 동물 클릭 → 드래그로 회전
        else setCursorFree(window, true); // 선택 시 커서 해제
    } else if (cursorFree) {
        setCursorFree(window, false); // 빈 곳 클릭 → 선택 해제 + 1인칭 복귀
    }
}

// 휠: 선택한 동물 확대/축소 (커서 해제 중, ImGui 위가 아닐 때)
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    if (!cursorFree || UI::wantsMouse()) return;
    if (scene.selected < 0 || scene.selected >= (int)scene.animals.size()) return;
    arcball.zoom(scene.animals[scene.selected], (float)yoffset);
}

void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos)
{
    // 화면 전체를 arcball 구로 보고 드래그 → 선택한 동물 회전 (회전축은 화면 기준)
    if (!rotating || !cursorFree) return;
    if (scene.selected < 0 || scene.selected >= (int)scene.animals.size()) return;

    int w, h;
    glfwGetWindowSize(window, &w, &h); // 커서 좌표는 창 좌표계 (프레임버퍼 아님)
    glm::vec2 cur((float)xpos, (float)ypos);
    arcball.rotate(scene.animals[scene.selected], lastMouse, cur, glm::ivec2(w, h), camera.getViewMatrix());
    lastMouse = cur;
}
