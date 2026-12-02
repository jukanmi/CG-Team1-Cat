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
#include "ShadowMap.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void keyboard_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos);

// Camera object for viewing
// 현수: FirstPersonCamera 도입
FirstPersonCamera camera;
ShaderProgram shader;
ShaderProgram depthShader;
ShadowMap shadowMap;
Scene scene;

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
    if (!shadowMap.init(2048))
        return false;
    if (!scene.init())
        return false;

    camera = FirstPersonCamera();
    camera.aspect = (GLfloat)SCR_WIDTH / (GLfloat)SCR_HEIGHT;
    camera.zFar = 100.0f; // 바닥 40x40이 잘리지 않게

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
    scene.draw(shader);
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

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    if (!init()) {
        return -1;
    }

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

        // 카메라 마우스 입력 처리
        camera.processMouse(window, prevXPos, prevYPos);

        // 커서 위치 갱신
        glfwGetCursorPos(window, &prevXPos, &prevYPos);

        display();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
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
    if (action == GLFW_PRESS && key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, true);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        //if (action == GLFW_PRESS) camera.startDrag((float)xpos, (float)ypos, SCR_WIDTH, SCR_HEIGHT);
        //else if (action == GLFW_RELEASE) camera.endDrag();
    }
}

void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos)
{
    //camera.drag((float)xpos, (float)ypos, SCR_WIDTH, SCR_HEIGHT);
}
