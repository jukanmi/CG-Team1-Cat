// [역할] ArcballCamera: 선택한 동물을 마우스 드래그로 회전·확대해 보는 시점을 제공한다

#include "ArcballCamera.h"

#include <cmath>

glm::mat4 ArcballCamera::getViewMatrix() const
{
    glm::vec3 eyeDir = camQuat * glm::vec3(0.0f, 0.0f, camDist);
    glm::vec3 eyePos = atPoint + eyeDir;
    glm::vec3 up = camQuat * glm::vec3(0.0f, 1.0f, 0.0f);
    return glm::lookAt(eyePos, atPoint, up);
}

glm::mat4 ArcballCamera::getProjMatrix() const
{
    return glm::perspective(glm::radians(fovy), aspect, zNear, zFar);
}

void ArcballCamera::startDrag(float x, float y, int width, int height)
{
    dragging = true;
    prevPos = mapToSphere(x, y, width, height);
}

void ArcballCamera::endDrag()
{
    dragging = false;
}

void ArcballCamera::drag(float x, float y, int width, int height)
{
    if (!dragging) return;

    glm::vec3 curPos = mapToSphere(x, y, width, height);

    glm::vec3 axis = glm::cross(prevPos, curPos);
    float w = glm::dot(prevPos, curPos);
    glm::quat q = glm::normalize(glm::quat(w, axis.x, axis.y, axis.z));
    camQuat = q * camQuat;

    prevPos = curPos;
}

glm::vec3 ArcballCamera::mapToSphere(float x, float y, int width, int height) const
{
    float nx = 2.0f * x / width - 1.0f;
    float ny = 1.0f - 2.0f * y / height;

    float len2 = nx * nx + ny * ny;
    if (len2 <= 1.0f) {
        return glm::vec3(nx, ny, sqrtf(1.0f - len2));
    }
    // project (nx, ny, 0) to the arcball.
    return glm::normalize(glm::vec3(nx, ny, 0.0f));
}
