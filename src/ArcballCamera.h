#pragma once

// [역할] ArcballCamera: 선택한 동물을 마우스 드래그로 회전·확대해 보는 시점을 제공한다

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Camera-related parameters + arcball control
class ArcballCamera
{
public:
    // Projection transformation parameters
    GLfloat zNear = 0.1f, zFar = 10.0f;
    GLfloat fovy = 45.0f; // field-of-view in y direction angle (in degrees)
    GLfloat aspect = 1.0f; // viewport aspect ratio

    /* Camera information. */
    glm::vec3 atPoint = glm::vec3(0.0f, 0.0f, 0.0f);
    float camDist = 2.0f;
    glm::quat camQuat = glm::quat(1, 0, 0, 0);

    /* Arcball state. */
    bool dragging = false;
    glm::vec3 prevPos = glm::vec3(0.0f, 0.0f, 1.0f);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjMatrix() const;

    // x, y: cursor position in pixels, width/height: window size
    void startDrag(float x, float y, int width, int height);
    void endDrag();
    void drag(float x, float y, int width, int height);

private:
    glm::vec3 mapToSphere(float x, float y, int width, int height) const;
};
