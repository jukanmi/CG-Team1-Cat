#pragma once

// [역할] Reflection: 수면 기준으로 뒤집은 카메라로 그린 반사 텍스처 (FBO)

#include <glad/glad.h>
#include <glm/glm.hpp>

class Reflection
{
public:
    GLuint fbo = 0, colorTex = 0, depthRb = 0;
    int w = 0, h = 0;

    // 화면 크기에 맞춰 (재)생성. 크기가 같으면 아무것도 안 함
    bool resize(int width, int height);
    void begin() const; // 바인딩 + 클리어(알파 0 = 반사 없음)
    void end(int viewportWidth, int viewportHeight) const;
    void bind(GLuint unit) const;

    // 수면 y=waterY 기준 거울 변환 (view에 오른쪽에서 곱함)
    static glm::mat4 mirror(float waterY);
};
