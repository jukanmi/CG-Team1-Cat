// [역할] ArcballCamera: 선택한 동물을 마우스 드래그로 회전·확대해 보는 시점을 제공한다

#include "ArcballCamera.h"

#include <cmath>
#include <glm/gtc/type_ptr.hpp>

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

void ArcballCamera::syncBVH(Animal& animal)
{
    if (animal.node)
        animal.node->setTransform(animal.model.transform);
    if (bvhRoot)
        bvhRoot->refit();
}

// transform = T(position) * R * S 구조라고 가정. 회전·확대는 position(동물 발밑)을 중심으로
static glm::mat4 aroundPivot(const glm::vec3& pivot, const glm::mat4& m)
{
    return glm::translate(glm::mat4(1.0f), pivot) * m * glm::translate(glm::mat4(1.0f), -pivot);
}

void ArcballCamera::rotate(Animal& animal, const glm::vec2& prevMouse, const glm::vec2& curMouse, const glm::ivec2& screenSize, const glm::mat4& view)
{
    glm::vec3 p0 = mapToSphere(prevMouse.x, prevMouse.y, screenSize.x, screenSize.y);
    glm::vec3 p1 = mapToSphere(curMouse.x, curMouse.y, screenSize.x, screenSize.y);

    glm::vec3 axis = glm::cross(p0, p1);       // 뷰 공간 회전축
    if (glm::length(axis) < 1e-6f) return;     // 안 움직였거나 정반대 → 축 없음

    // 뷰 공간 축 → 월드 공간 축 (view 회전부의 역 = 전치)
    axis = glm::transpose(glm::mat3(view)) * axis;
    glm::quat q = glm::normalize(glm::quat(glm::dot(p0, p1), axis.x, axis.y, axis.z));

    rotateBy(animal, q);
}

void ArcballCamera::rotateBy(Animal& animal, const glm::quat& delta)
{
    animal.model.transform = aroundPivot(animal.position, glm::mat4_cast(delta)) * animal.model.transform;
    syncBVH(animal);
}

void ArcballCamera::move(Animal& animal, const glm::vec3& delta)
{
    animal.position += delta;
    animal.model.transform = glm::translate(glm::mat4(1.0f), delta) * animal.model.transform;
    syncBVH(animal);
}

void ArcballCamera::zoom(Animal& animal, float delta)
{
    const float STEP = 0.1f;                  // 스크롤 1칸당 약 10%
    const float MIN_SCALE = 0.5f, MAX_SCALE = 5.0f;

    float cur = glm::length(glm::vec3(animal.model.transform[0])); // 현재 균등 스케일
    float next = glm::clamp(cur * std::exp(delta * STEP), MIN_SCALE, MAX_SCALE);

    glm::mat4 s = glm::scale(glm::mat4(1.0f), glm::vec3(next / cur));
    animal.model.transform = aroundPivot(animal.position, s) * animal.model.transform;
    syncBVH(animal);
}
