#pragma once

// [역할] Primitives: 기본 도형(구, 바닥 평면, 전시대 상자)을 코드로 제작한다

#include <glad/glad.h>

#include "Geometry.h"

// UV sphere centered at the origin, poles on the z axis. Fills positions/normals/texCoords and calls initGL().
bool createSphereMesh(GLfloat radius, int NumSectors, int NumStacks, TriMesh& mesh);

// Plane mesh on the xz plane (y = 0) centered at the origin, normal along +y. width = x, depth = z.
// Fills positions/normals/texCoords and calls initGL().
bool createPlaneMesh(GLfloat width, GLfloat depth, TriMesh& mesh);

// Box mesh centered at the origin, axis-aligned. Fills positions/normals/texCoords and calls initGL().
bool createBoxMesh(GLfloat width, GLfloat height, GLfloat depth, TriMesh& mesh);