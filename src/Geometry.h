#pragma once

// [역할] Geometry: 삼각형 메쉬(TriMesh)의 정점 데이터를 보관하고 GPU 버퍼 생성·렌더링을 한다

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>

class ShaderProgram;

// Vertex attribute locations (match layout(location = N) in shaders)
enum VertexAttrib { ATTR_POSITION = 0, ATTR_NORMAL = 1, ATTR_TEXCOORD = 2, ATTR_COLOR = 3 };

// Data structure for storing a triangular mesh
class TriMesh
{
public:
    int NumVertices = 0; // number of vertices in a mesh
    int NumTris = 0; // number of triangles in a mesh

    // buffers for graphics rendering
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0; // element buffer object for vertex indices

    std::vector<glm::vec4> vertices; // vertex positions
    std::vector<glm::vec3> normals; // vertex normals (needed for Phong)
    std::vector<glm::vec2> texCoords; // texture coordinates
    std::vector<glm::vec3> vertColors; // vertex colors

    int useSingleColor = 1; // If TRUE, a single color is used
    glm::vec3 segColor = glm::vec3(0.8f); // Used when useSingleColor is TRUE (acts as Kd)

    GLuint texture = 0; // diffuse texture, 0 = none (shader uses segColor only)

    glm::mat4 modelTransform = glm::mat4(1.0f); // instance(model) transformation matrix

    std::vector<unsigned int> indices; // 3 * numTris indices

    // Auxiliary variables for bounding volume
    glm::vec3 bboxMin; // the lower left corner of the bounding box
    glm::vec3 bboxMax; // the upper right corner of the bounding box
    glm::vec3 objCenter; // center point of the object

    // ponytail: no destructor freeing GL buffers, TriMesh gets copied inside std::vector<TriMesh>
    // (double delete). Buffers live until the context dies; add move-only ownership if meshes get reloaded.

    void initGL();

    void render(const ShaderProgram& shader);

    // Create an axis-aligned bounding box of the object
    void buildBoundingBox();

    // Set the model transformation matrix of the object so that
    // the centroid of the object becomes the origin and the
    // size of object becomes the order of magnitude of 1
    // after transformation
    void scaleObjectWithBBox(bool verbose = false);
};
