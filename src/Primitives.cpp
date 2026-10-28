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
