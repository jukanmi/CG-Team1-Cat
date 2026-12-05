// [역할] ShadowMap: 광원 시점 깊이 맵을 만들어 그림자를 표현한다

#include "ShadowMap.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cfloat>
#include <cmath>
#include <iostream>

static glm::vec3 boxCorner(const glm::vec3& lo, const glm::vec3& hi, int i)
{
    return glm::vec3((i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z);
}

bool ShadowMap::init(int resolution)
{
    size = resolution;

    glGenTextures(1, &depthTex);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (!complete)
        std::cerr << "ShadowMap: framebuffer incomplete" << std::endl;
    return complete;
}

void ShadowMap::update(const glm::vec3& lightDir,
                       const glm::vec3& casterMin, const glm::vec3& casterMax,
                       const glm::vec3& sceneMin, const glm::vec3& sceneMax)
{
    if (glm::length(lightDir) < 1e-4f)
        return;

    glm::vec3 dir = glm::normalize(lightDir);
    glm::vec3 center = 0.5f * (sceneMin + sceneMax);
    float radius = 0.5f * glm::length(sceneMax - sceneMin) + 1.0f;
    glm::vec3 up = (std::fabs(dir.y) > 0.99f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    glm::mat4 lightView = glm::lookAt(center - dir * (2.0f * radius), center, up);

    glm::vec3 xyMin(FLT_MAX), xyMax(-FLT_MAX);
    for (int i = 0; i < 8; i++) {
        glm::vec3 p = glm::vec3(lightView * glm::vec4(boxCorner(casterMin, casterMax, i), 1.0f));
        xyMin = glm::min(xyMin, p);
        xyMax = glm::max(xyMax, p);
    }

    float zNear = FLT_MAX, zFar = -FLT_MAX;
    for (int i = 0; i < 8; i++) {
        glm::vec3 p = glm::vec3(lightView * glm::vec4(boxCorner(sceneMin, sceneMax, i), 1.0f));
        zNear = std::fmin(zNear, -p.z);
        zFar = std::fmax(zFar, -p.z);
    }

    const float pad = 0.5f;
    glm::mat4 lightProj = glm::ortho(xyMin.x - pad, xyMax.x + pad,
                                     xyMin.y - pad, xyMax.y + pad,
                                     zNear - pad, zFar + pad);
    lightSpaceMatrix = lightProj * lightView;
}

void ShadowMap::beginPass() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, size, size);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
}

void ShadowMap::endPass(int viewportWidth, int viewportHeight) const
{
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, viewportWidth, viewportHeight);
}

void ShadowMap::bind(GLuint unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glActiveTexture(GL_TEXTURE0);
}
