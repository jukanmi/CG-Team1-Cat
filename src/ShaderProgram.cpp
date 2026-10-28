// [역할] ShaderProgram: GLSL 셰이더를 컴파일·링크하고 uniform 값을 설정한다

#include "ShaderProgram.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// Read the whole file into a string. Empty string on failure.
static std::string readShaderSource(const char* shaderFile)
{
    std::ifstream in(shaderFile);
    if (!in) return "";
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static GLuint compileShader(const char* filename, GLenum type)
{
    std::string src = readShaderSource(filename);
    if (src.empty()) {
        std::cerr << "Failed to read " << filename << std::endl;
        return 0;
    }

    GLuint shader = glCreateShader(type);
    const GLchar* p = src.c_str();
    glShaderSource(shader, 1, &p, NULL);
    glCompileShader(shader);

    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint logSize;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logSize);
        std::string log(logSize, '\0');
        glGetShaderInfoLog(shader, logSize, NULL, &log[0]);
        std::cerr << filename << " failed to compile:\n" << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool ShaderProgram::initShader(const char* vShaderFile, const char* fShaderFile)
{
    GLuint vs = compileShader(vShaderFile, GL_VERTEX_SHADER);
    GLuint fs = compileShader(fShaderFile, GL_FRAGMENT_SHADER);
    if (!vs || !fs) return false;

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint logSize;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logSize);
        std::string log(logSize, '\0');
        glGetProgramInfoLog(program, logSize, NULL, &log[0]);
        std::cerr << "Shader program failed to link:\n" << log << std::endl;
        return false;
    }

    glUseProgram(program);
    return true;
}

void ShaderProgram::use() const
{
    glUseProgram(program);
}

void ShaderProgram::setInt(const char* name, int v) const
{
    glUniform1i(glGetUniformLocation(program, name), v);
}

void ShaderProgram::setFloat(const char* name, float v) const
{
    glUniform1f(glGetUniformLocation(program, name), v);
}

void ShaderProgram::setVec3(const char* name, const glm::vec3& v) const
{
    glUniform3fv(glGetUniformLocation(program, name), 1, glm::value_ptr(v));
}

void ShaderProgram::setMat4(const char* name, const glm::mat4& m) const
{
    glUniformMatrix4fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(m));
}
