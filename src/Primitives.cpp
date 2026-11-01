// [역할] Primitives: 기본 도형(구, 바닥 평면, 전시대 상자)을 코드로 제작한다

#include "Primitives.h"

#include <cmath>
#include <iostream>

bool createSphereMesh(GLfloat radius, int NumSectors, int NumStacks, TriMesh& mesh)
{
    if (NumSectors < 3 || NumStacks < 2) {
        std::cerr << "Invalid number of sectors or stacks." << std::endl;
        return false;
    }
    mesh.vertices.clear();
    mesh.normals.clear();
    mesh.indices.clear();
    mesh.texCoords.clear();

    GLfloat x, y, z, xy, _PI = acos(-1.0f);
    GLfloat stackStep = _PI / NumStacks;
    GLfloat sectorStep = 2 * _PI / NumSectors;

    //compute vertices
    for (int i = 0; i <= NumStacks; i++) {
        float stackAngle = _PI / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        xy = radius * cosf(stackAngle);             // r * cos(u)
        z = radius * sinf(stackAngle);              // r * sin(u)

        for (int j = 0; j <= NumSectors; j++) {
            float sectorAngle = j * sectorStep;           // starting from 0 to 2pi

            // vertex position (x, y, z)
            x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
            y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)

            mesh.vertices.push_back(glm::vec4(x, y, z, 1.0f));
            mesh.normals.push_back(glm::vec3(x, y, z) / radius);
            mesh.texCoords.push_back(glm::vec2((float)j / NumSectors, (float)i / NumStacks));
        }
    }

    //create indices
    for (int i = 0; i < NumStacks; ++i) {
        int k1 = i * (NumSectors + 1);     // beginning of current stack
        int k2 = k1 + NumSectors + 1;      // beginning of next stack

        for (int j = 0; j < NumSectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                mesh.indices.push_back(k1);
                mesh.indices.push_back(k2);
                mesh.indices.push_back(k1 + 1);
            }

            if (i != (NumStacks - 1)) {
                mesh.indices.push_back(k1 + 1);
                mesh.indices.push_back(k2);
                mesh.indices.push_back(k2 + 1);
            }
        }
    }

    mesh.initGL();
    return true;
}

bool createPlaneMesh(GLfloat width, GLfloat depth, TriMesh& mesh)
{
    mesh.vertices.clear();
    mesh.normals.clear();
    mesh.indices.clear();
    mesh.texCoords.clear();
    GLfloat halfWidth = width / 2.0f;
    GLfloat halfDepth = depth / 2.0f;
    // Define vertices on the xz plane (y = 0), CCW seen from above
    mesh.vertices.push_back(glm::vec4(-halfWidth, 0.0f, halfDepth, 1.0f));  // Bottom-left (near)
    mesh.vertices.push_back(glm::vec4(halfWidth, 0.0f, halfDepth, 1.0f));   // Bottom-right (near)
    mesh.vertices.push_back(glm::vec4(halfWidth, 0.0f, -halfDepth, 1.0f));  // Top-right (far)
    mesh.vertices.push_back(glm::vec4(-halfWidth, 0.0f, -halfDepth, 1.0f)); // Top-left (far)
    // Define normals (pointing up, +y)
    for (int i = 0; i < 4; ++i) {
        mesh.normals.push_back(glm::vec3(0.0f, 1.0f, 0.0f));
    }
    // Define texture coordinates
    mesh.texCoords.push_back(glm::vec2(0.0f, 0.0f)); // Bottom-left
    mesh.texCoords.push_back(glm::vec2(1.0f, 0.0f)); // Bottom-right
    mesh.texCoords.push_back(glm::vec2(1.0f, 1.0f)); // Top-right
    mesh.texCoords.push_back(glm::vec2(0.0f, 1.0f)); // Top-left
    // Define indices for two triangles
    mesh.indices.push_back(0);
    mesh.indices.push_back(1);
    mesh.indices.push_back(2);
    mesh.indices.push_back(2);
    mesh.indices.push_back(3);
    mesh.indices.push_back(0);
    mesh.initGL();
    return true;
}

bool createBoxMesh(GLfloat width, GLfloat height, GLfloat depth, TriMesh& mesh)
{
    if (width <= 0 || height <= 0 || depth <= 0) {
        std::cerr << "Invalid box size." << std::endl;
        return false;
    }
    mesh.vertices.clear();
    mesh.normals.clear();
    mesh.indices.clear();
    mesh.texCoords.clear();

    glm::vec3 half(width / 2.0f, height / 2.0f, depth / 2.0f);

    // 면마다 {법선 n, 면 위 축 u, v}. u x v = n 이라 바깥에서 볼 때 CCW
    // 모서리를 면끼리 공유하지 않음 (면마다 정점 4개) → 면별 법선이 섞이지 않음
    const glm::vec3 faces[6][3] = {
        { { 1, 0, 0}, { 0, 0,-1}, {0, 1, 0} }, // +X
        { {-1, 0, 0}, { 0, 0, 1}, {0, 1, 0} }, // -X
        { { 0, 1, 0}, { 1, 0, 0}, {0, 0,-1} }, // +Y (윗면)
        { { 0,-1, 0}, { 1, 0, 0}, {0, 0, 1} }, // -Y (밑면)
        { { 0, 0, 1}, { 1, 0, 0}, {0, 1, 0} }, // +Z
        { { 0, 0,-1}, {-1, 0, 0}, {0, 1, 0} }, // -Z
    };
    const glm::vec2 corners[4] = { {-1, -1}, {1, -1}, {1, 1}, {-1, 1} };

    for (const auto& face : faces) {
        const glm::vec3& n = face[0];
        const glm::vec3& u = face[1];
        const glm::vec3& v = face[2];
        unsigned int base = (unsigned int)mesh.vertices.size();

        for (const glm::vec2& c : corners) {
            mesh.vertices.push_back(glm::vec4((n + c.x * u + c.y * v) * half, 1.0f));
            mesh.normals.push_back(n);
            mesh.texCoords.push_back(c * 0.5f + 0.5f); // (-1..1) → (0..1)
        }
        mesh.indices.insert(mesh.indices.end(), { base, base + 1, base + 2, base + 2, base + 3, base });
    }

    mesh.initGL();
    return true;
}
