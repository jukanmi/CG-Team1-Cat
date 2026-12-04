#pragma once

// [역할] ShadowMap: 광원 시점 깊이 맵을 만들어 그림자를 표현한다

#include <glad/glad.h>
#include <glm/glm.hpp>

class ShadowMap
{
public:
    GLuint fbo = 0;
    GLuint depthTex = 0;
    int size = 2048;
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);

    bool init(int resolution = 2048);
    void update(const glm::vec3& lightDir,
                const glm::vec3& casterMin, const glm::vec3& casterMax,
                const glm::vec3& sceneMin, const glm::vec3& sceneMax);
    void beginPass() const;
    void endPass(int viewportWidth, int viewportHeight) const;
    void bind(GLuint unit) const;
};
