// [역할] Texture: 이미지 파일을 읽어 OpenGL 텍스처로 만든다

#include "Texture.h"

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static GLuint uploadTexture(unsigned char* data, int width, int height, int channels);

GLuint loadTexture(const char* filename)
{
    int width, height, channels;
    unsigned char* data = stbi_load(filename, &width, &height, &channels, 0);
    if (!data) {
        std::cerr << "Failed to load " << filename << std::endl;
        return 0;
    }
    return uploadTexture(data, width, height, channels);
}

GLuint loadTextureFromMemory(const unsigned char* bytes, int len)
{
    int width, height, channels;
    unsigned char* data = stbi_load_from_memory(bytes, len, &width, &height, &channels, 0);
    if (!data) {
        std::cerr << "Failed to load embedded texture" << std::endl;
        return 0;
    }
    return uploadTexture(data, width, height, channels);
}

// stbi 픽셀 → GL 텍스처 (data는 여기서 해제)
static GLuint uploadTexture(unsigned char* data, int width, int height, int channels)
{
    GLenum format = (channels == 1) ? GL_RED : (channels == 4) ? GL_RGBA : GL_RGB;

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return tex;
}
