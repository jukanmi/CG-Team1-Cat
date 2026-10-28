#pragma once

// [역할] ShaderProgram: GLSL 셰이더를 컴파일·링크하고 uniform 값을 설정한다

#include <glad/glad.h>
#include <glm/glm.hpp>

class ShaderProgram
{
public:
    GLuint program = 0;

    // Compile + link vertex/fragment shader files (based on InitShader).
    // Returns false on failure (error log goes to std::cerr).
    bool initShader(const char* vShaderFile, const char* fShaderFile);

    void use() const;

    void setInt(const char* name, int v) const;
    void setFloat(const char* name, float v) const;
    void setVec3(const char* name, const glm::vec3& v) const;
    void setMat4(const char* name, const glm::mat4& m) const;

    void setViewMat(const glm::mat4& m) const { setMat4("view", m); }
    void setProjMat(const glm::mat4& m) const { setMat4("projection", m); }
};
