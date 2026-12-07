#pragma once

// [역할] FirstPersonCamera: WASD + 마우스로 걸어다니는 1인칭 시점을 제공한다
// 1인칭 카메라 (WASD + 마우스)
// - position, yaw, pitch, 이동 속도, 마우스 감도
// - getViewMatrix() / getProjMatrix(): ArcballCamera와 같은 형태
// - processKeyboard(dir, dt), processMouse(dx, dy)
// -> 현수: 키보드콜백에 이동 넣으면 부자연스러워서 매프레임 processKeyboard 호출하는걸로 바꿈.
// -> 현수: 그래서 프로세스키보드는 키보드콜백에서 dir 계산 후 넘겨받는게 아니라 함수 내에서 dir 계산함.
// -> 현수: processKeyboard(window, dt)로 메인에서 윈도우랑 dt 넘겨줌.
// -> 현수: 마우스도 마찬가지일듯?
// - 이동 시 BVH로 충돌 검사 (벽/전시대 통과 방지)

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <BVH.h>

// Camera-related parameters
class FirstPersonCamera
{
public:
    // Projection transformation parameters
    GLfloat zNear = 0.1f, zFar = 10.0f;
    GLfloat fovy = 45.0f; // field-of-view in y direction angle (in degrees)
    GLfloat aspect = 1.0f; // viewport aspect ratio

    void processKeyboard(GLFWwindow* window, GLfloat dt);
    void processMouse(GLFWwindow* window, double prevXPos, double prevYPos);
    void setPosition(const glm::vec3& p) { position = p; } // 시작 위치 지정용
    bool isFlying() const { return flying; }
    void setFlying(bool on);
    GLfloat flySpeed = 2.0f;
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjMatrix() const;

    // 피킹용: 마우스 위치(창 좌표, 왼쪽 위 원점)를 월드 레이로 바꾼다
    // - screenSize는 mousePos와 같은 좌표계 (glfwGetWindowSize)
    // - outDir은 near→far 벡터, 정규화하지 않음 (Scene::pick에서 t 비교 기준)
    // - 화면 크기가 0이면 false
    bool screenToRay(const glm::vec2& mousePos, const glm::ivec2& screenSize,
                     glm::vec3& outOrigin, glm::vec3& outDir) const;

    // 이동 충돌 검사용. Scene::init() 뒤에 &scene.animalBVH를 넣어 줄 것. nullptr이면 검사 안 함
    const bvh::BVH* collisionBVH = nullptr; // Scene이 소유, 가리키기만 함

    // 플레이어 몸통 박스 (월드). 눈 위치 기준으로 발끝까지
    bvh::AABB playerBox() const;

private:
    // 플레이어 박스 크기: 눈에서 발끝까지 EYE_HEIGHT, 머리 위 여유 HEAD, 가로/세로 반지름 RADIUS
    static constexpr GLfloat EYE_HEIGHT = 1.5f;
    static constexpr GLfloat HEAD = 0.1f;
    static constexpr GLfloat RADIUS = 0.3f;

    // 카메라 위치, 이동속도
    glm::vec3 position = glm::vec3(0.0f, 1.5f, 0.0f);
    GLfloat moveSpeed = 5.0f;

    // 카메라 회전 좌우, 위아래, 바라보는 방향, 마우스 감도
    GLfloat yaw = -90.0f;
    GLfloat pitch = 0.0f;
    glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
    GLfloat mouseSensitivity = 0.1f;

    bool flying = false;
    GLfloat walkY = 1.5f;

    void move(glm::vec3 moveDir, GLfloat dt);
    void look();
};
