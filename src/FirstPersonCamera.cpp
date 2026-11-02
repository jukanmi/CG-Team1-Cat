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

void FirstPersonCamera::move(glm::vec3 moveDir, GLfloat dt)
{
    position = position + moveDir * moveSpeed * dt;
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
