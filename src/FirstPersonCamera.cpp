// [역할] FirstPersonCamera: WASD + 마우스로 걸어다니는 1인칭 시점을 제공한다

#include "FirstPersonCamera.h"
#include <GLFW/glfw3.h>

// FirstPersonCamera.h 선언의 구현

void FirstPersonCamera::processKeyboard(GLFWwindow* window, GLfloat dt)
{
    glm::vec3 dir = glm::vec3(0.0f, 0.0f, 0.0f);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        dir += glm::vec3(0.0f, 0.0f, 1.0f);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        dir += glm::vec3(-1.0f, 0.0f, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        dir += glm::vec3(0.0f, 0.0f, -1.0f);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        dir += glm::vec3(1.0f, 0.0f, 0.0f);

    if (flying) {
        GLfloat up = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) up += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) up -= 1.0f;
        GLfloat boost = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 3.0f : 1.0f;

        glm::vec3 moveDir(0.0f);
        if (dir != glm::vec3(0.0f)) {
            dir = glm::normalize(dir);
            moveDir += dir.x * glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
            moveDir += dir.z * glm::normalize(glm::vec3(front.x, 0.0f, front.z));
        }
        moveDir.y += up;
        if (moveDir != glm::vec3(0.0f)) {
            position += moveDir * moveSpeed * flySpeed * boost * dt;
            position.y = glm::max(position.y, 0.3f);
        }
        return;
    }
   
    // 실제로 입력 있으면 처리
    if (dir != glm::vec3(0.0f, 0.0f, 0.0f))
    {
        dir = glm::normalize(dir); // 대각선 이동도 동일한 속도로 처리
        glm::vec3 moveDir = glm::vec3(0.0f, 0.0f, 0.0f);
        moveDir = moveDir + dir.x * glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
        moveDir = moveDir + dir.z * glm::normalize(glm::vec3(front.x, 0.0f, front.z));
        move(moveDir, dt);
    }
}

void FirstPersonCamera::processMouse(GLFWwindow* window, double prevXPos, double prevYPos)
{
    double x;
    double y;
    glfwGetCursorPos(window, &x, &y);
    GLfloat dx = x - prevXPos;
    GLfloat dy = prevYPos - y; // y는 화면 아래 방향이 +
    yaw += dx * mouseSensitivity;
    
    if (yaw > 360.0f)
        yaw -= 360.0f;

    if (yaw < 0.0f)
        yaw += 360.0f;

    pitch += dy * mouseSensitivity;
    if (pitch < -89.0f)
        pitch = -89.0f;
    if (pitch > 89.0f)
        pitch = 89.0f;
    look();
}

glm::mat4 FirstPersonCamera::getViewMatrix() const
{
    glm::vec3 atPoint = position + front;
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    return glm::lookAt(position, atPoint, up);
}

glm::mat4 FirstPersonCamera::getProjMatrix() const
{
    return glm::perspective(glm::radians(fovy), aspect, zNear, zFar);
}

bool FirstPersonCamera::screenToRay(const glm::vec2& mousePos, const glm::ivec2& screenSize,
                                    glm::vec3& outOrigin, glm::vec3& outDir) const
{
    if (screenSize.x <= 0 || screenSize.y <= 0) return false; // 최소화 상태 등

    // 1. 화면 좌표 → NDC. 마우스 y는 위에서 아래로 커지고 NDC y는 아래에서 위로 커지므로 뒤집는다
    float x = 2.0f * mousePos.x / screenSize.x - 1.0f;
    float y = 1.0f - 2.0f * mousePos.y / screenSize.y;

    // 2. NDC의 near(z=-1), far(z=1) 두 점을 월드 좌표로 되돌린다
    glm::mat4 invVP = glm::inverse(getProjMatrix() * getViewMatrix());
    glm::vec4 nearW = invVP * glm::vec4(x, y, -1.0f, 1.0f);
    glm::vec4 farW  = invVP * glm::vec4(x, y,  1.0f, 1.0f);
    nearW /= nearW.w; // 원근 나눗셈 되돌리기
    farW  /= farW.w;

    outOrigin = glm::vec3(nearW);
    outDir    = glm::vec3(farW - nearW);
    return true;
}

bvh::AABB FirstPersonCamera::playerBox() const
{
    return bvh::AABB(position - glm::vec3(RADIUS, EYE_HEIGHT, RADIUS),
                     position + glm::vec3(RADIUS, HEAD, RADIUS));
}

void FirstPersonCamera::move(glm::vec3 moveDir, GLfloat dt)
{
    glm::vec3 oldPosition = position;
    position = position + moveDir * moveSpeed * dt;

    // 동물과 닿으면 이번 이동 취소
    if (collisionBVH && collisionBVH->collides(playerBox()))
        position = oldPosition;
}

void FirstPersonCamera::setFlying(bool on)
{
    if (on == flying) return;
    if (on) walkY = position.y;
    else position.y = walkY;
    flying = on;
}

void FirstPersonCamera::look()
{
    GLfloat radYaw = glm::radians(yaw);
    GLfloat radPitch = glm::radians(pitch);
    front.x = glm::cos(radPitch) * glm::cos(radYaw);
    front.y = glm::sin(radPitch);
    front.z = glm::cos(radPitch) * glm::sin(radYaw);

    front = glm::normalize(front);
}
