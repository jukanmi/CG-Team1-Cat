#pragma once

// [역할] ArcballCamera: 선택한 동물을 마우스 드래그로 회전·확대해 보는 시점을 제공한다

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Model.h>

class FirstPersonCamera;

// Camera-related parameters + arcball control
class ArcballCamera
{
private:
    glm::quat camQuat = glm::quat(1, 0, 0, 0);

    /* Arcball state. */
    bool dragging = false;
    glm::vec3 prevPos = glm::vec3(0.0f, 0.0f, 1.0f);

    // x, y: cursor position in pixels, width/height: window size
    void startDrag(float x, float y, int width, int height);
    void endDrag();
    void drag(float x, float y, int width, int height);
   
    glm::vec3 mapToSphere(float x, float y, int width, int height) const;

    // animal.model.transform을 바꾼 뒤 호출: animalBVH refit (피킹이 새 위치를 따라가게)
    // 다른 동물과 삼각형이 닿으면 oldTransform/oldPosition으로 되돌리고 false
    bool syncBVH(Animal& animal, const glm::mat4& oldTransform, const glm::vec3& oldPosition);

public:
    // Scene::init() 뒤에 &scene.animalBVH를 넣어 줄 것. nullptr이면 refit 생략
    bvh::BVH* animalBVH = nullptr; // Scene이 소유, 여기선 가리키기만 함 (delete 금지)
    const FirstPersonCamera* player = nullptr; // 동물이 플레이어 박스와 겹치면 조작 취소. nullptr이면 검사 생략

    // 선택한 동물 조작. 구현은 BVH/Picking 연결 후
    // prevMouse, curMouse: 이전/현재 커서 픽셀 좌표 (드래그 한 프레임분)
    // view: 현재 시점(1인칭) view 행렬 → 화면 기준 회전축을 월드로 변환하는 데 사용
    void rotate(Animal& animal, const glm::vec2& prevMouse, const glm::vec2& curMouse,
                const glm::ivec2& screenSize, const glm::mat4& view);
    void rotateBy(Animal& animal, const glm::quat& delta); // 월드 기준 회전 (동물 발밑 중심). ImGui 슬라이더용
    void move(Animal& animal, const glm::vec3& delta); // 월드 좌표 기준 이동
    void zoom(Animal& animal, float delta);            // 스크롤 값만큼 확대/축소
};
