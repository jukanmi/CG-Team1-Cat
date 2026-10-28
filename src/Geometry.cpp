// [역할] Geometry: 삼각형 메쉬(TriMesh)의 정점 데이터를 보관하고 GPU 버퍼 생성·렌더링을 한다

#include "Geometry.h"
#include "ShaderProgram.h"

#include <cfloat>
#include <iostream>

#define BUFFER_OFFSET(x)  ((const void*) (x))

void TriMesh::initGL()
{
    NumVertices = (int)vertices.size();
    NumTris = (int)(indices.size() / 3);

    bool hasNormals = normals.size() == vertices.size();
    bool hasTexCoords = texCoords.size() == vertices.size();
    bool hasColors = vertColors.size() == vertices.size();
    useSingleColor = hasColors ? 0 : 1;

    // one VBO, attributes stored back to back: [positions][normals][texCoords][colors]
    size_t posSize = sizeof(glm::vec4) * vertices.size();
    size_t nrmSize = hasNormals ? sizeof(glm::vec3) * normals.size() : 0;
    size_t texSize = hasTexCoords ? sizeof(glm::vec2) * texCoords.size() : 0;
    size_t colSize = hasColors ? sizeof(glm::vec3) * vertColors.size() : 0;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, posSize + nrmSize + texSize + colSize, NULL, GL_STATIC_DRAW);

    size_t offset = 0;
    glBufferSubData(GL_ARRAY_BUFFER, offset, posSize, vertices.data());
    glEnableVertexAttribArray(ATTR_POSITION);
    glVertexAttribPointer(ATTR_POSITION, 4, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(offset));
    offset += posSize;

    if (hasNormals) {
        glBufferSubData(GL_ARRAY_BUFFER, offset, nrmSize, normals.data());
        glEnableVertexAttribArray(ATTR_NORMAL);
        glVertexAttribPointer(ATTR_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(offset));
        offset += nrmSize;
    }
    if (hasTexCoords) {
        glBufferSubData(GL_ARRAY_BUFFER, offset, texSize, texCoords.data());
        glEnableVertexAttribArray(ATTR_TEXCOORD);
        glVertexAttribPointer(ATTR_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(offset));
        offset += texSize;
    }
    if (hasColors) {
        glBufferSubData(GL_ARRAY_BUFFER, offset, colSize, vertColors.data());
        glEnableVertexAttribArray(ATTR_COLOR);
        glVertexAttribPointer(ATTR_COLOR, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(offset));
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * indices.size(),
        indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void TriMesh::render(const ShaderProgram& shader)
{
    // set model (instance) transformation
    shader.setMat4("model", modelTransform);

    // set a flag for constant color
    shader.setInt("bSegColor", useSingleColor);
    if (useSingleColor)
        shader.setVec3("segColor", segColor);

    // diffuse texture on unit 0
    shader.setInt("useTexture", texture != 0);
    if (texture) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        shader.setInt("tex", 0);
    }

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Create an axis-aligned bounding box of the object
void TriMesh::buildBoundingBox() {
    if (vertices.empty())
        return;

    bboxMin = glm::vec3(FLT_MAX, FLT_MAX, FLT_MAX);
    bboxMax = glm::vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX);

    for (size_t i = 0; i < vertices.size(); i++) {
        for (int k = 0; k < 3; k++) {
            if (vertices[i][k] < bboxMin[k])
                bboxMin[k] = vertices[i][k];
            if (vertices[i][k] > bboxMax[k])
                bboxMax[k] = vertices[i][k];
        }
    }
    objCenter = (bboxMin + bboxMax) * 0.5f;
}

// Set the model transformation matrix of the object so that
// the centroid of the object becomes  the origin and the
// size of object becomes the order of magnitude of 1
// after transformation
void TriMesh::scaleObjectWithBBox(bool verbose) {
    buildBoundingBox();

    // Find the longest side of the bounding box
    glm::vec3 objScale = bboxMax - bboxMin;

    float maxScale = objScale[0];
    maxScale = (objScale[1] > maxScale) ? objScale[1] : maxScale;
    maxScale = (objScale[2] > maxScale) ? objScale[2] : maxScale;

    if (verbose) {
        std::cout << "Size of the bounding box = (" <<
            objScale[0] << "," << objScale[1] << "," << objScale[2] << ")\n";
        std::cout << "Scale applied = " << (1 / maxScale) << "\n";
        std::cout << "Object center = (" <<
            objCenter[0] << "," << objCenter[1] << "," << objCenter[2] << ")\n";
    }

    // Scale the object by 1/maxScale
    modelTransform = glm::mat4(1.0f);
    modelTransform = glm::scale(modelTransform, glm::vec3(1.0f / maxScale));
    modelTransform = glm::translate(modelTransform, -objCenter);
}
