#pragma once

// [역할] Texture: 이미지 파일을 읽어 OpenGL 텍스처로 만든다

#include <glad/glad.h>

// Load an image file into a GL_TEXTURE_2D (REPEAT wrap, mipmapped). Returns 0 on failure.
GLuint loadTexture(const char* filename);
