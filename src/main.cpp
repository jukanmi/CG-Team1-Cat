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
#include "ArcballCamera.h"
#include "ShaderProgram.h"
#include "Scene.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void keyboard_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos);

// Camera object for viewing and arcball control
// ponytail: FirstPersonCamera 나오기 전까지 임시로 arcball로 씬 관람
ArcballCamera camera;
ShaderProgram shader;
Scene scene;

bool init()
{
    if (!shader.initShader("shaders/phong.vert", "shaders/phong.frag"))
        return false;
    if (!scene.init())
        return false;

    camera = ArcballCamera();
    camera.aspect = (GLfloat)SCR_WIDTH / (GLfloat)SCR_HEIGHT;
    camera.atPoint = glm::vec3(0.0f, 1.0f, -4.0f); // 동물 줄 중앙
    camera.camDist = 4.0f;
    camera.zFar = 100.0f; // 바닥 40x40이 잘리지 않게

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.5f, 0.7f, 0.9f, 1.0f);
    return true;
}

void display()
{
    glm::mat4 view = camera.getViewMatrix();

    shader.use();
    shader.setViewMat(view);
    shader.setProjMat(camera.getProjMatrix());
    shader.setVec3("viewPos", glm::vec3(glm::inverse(view)[3]));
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

    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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
        if (action == GLFW_PRESS) camera.startDrag((float)xpos, (float)ypos, SCR_WIDTH, SCR_HEIGHT);
        else if (action == GLFW_RELEASE) camera.endDrag();
    }
}

void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos)
{
    camera.drag((float)xpos, (float)ypos, SCR_WIDTH, SCR_HEIGHT);
}
