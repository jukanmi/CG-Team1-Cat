#pragma once

// [역할] BVH: 삼각형/동물을 경계 볼륨 트리로 묶어 레이 교차(피킹)를 빠르게 한다
// 구조: BvhNode(동물들) → TransformNode(동물 1마리, model.transform) → BvhNode(삼각형들) → Triangle
// - 삼각형 트리는 로컬 좌표로 로드 때 1번만 구축
// - 동물이 움직이면 TransformNode::setTransform 후 루트 refit()

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <vector>

class Model; // buildMeshBVH용 (정의는 BVH.cpp에서 include)

namespace bvh {

struct Ray {
    glm::vec3 origin{0.0f};
    glm::vec3 dir{0.0f};

    glm::vec3 at(float t) const { return origin + dir * t; }
};

class Surface;

struct HitRecord {
    float t = std::numeric_limits<float>::max();
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f};
    const Surface* object = nullptr;
    int id = -1; // 맞은 TransformNode의 id (= animals 인덱스)
};

struct AABB {
    glm::vec3 min{ std::numeric_limits<float>::max()};
    glm::vec3 max{-std::numeric_limits<float>::max()};

    AABB() = default;
    AABB(const glm::vec3& minVal, const glm::vec3& maxVal) : min(minVal), max(maxVal) {}

    bool hit(const Ray& r, float t0, float t1) const;
    float center(int axis) const;
    int longestAxis() const;

    static AABB combine(const AABB& a, const AABB& b);
    static AABB transform(const AABB& localBox, const glm::mat4& matrix);
};

// 일반화된 기하 객체 인터페이스 (삼각형, 구, 메시, BVH 노드 등)
class Surface {
public:
    virtual ~Surface() = default;
    virtual AABB boundingBox() const = 0;
    virtual bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const = 0;
};

// 삼각형 1개 (모델 로컬 좌표)
class Triangle : public Surface {
public:
    Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2);

    AABB boundingBox() const override { return bbox_; }
    bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const override; // Moller-Trumbore

private:
    glm::vec3 v0_, v1_, v2_;
    glm::vec3 normal_;
    AABB bbox_;
};

// 공간 이동/회전/크기 변환을 처리하는 래퍼 노드
class TransformNode : public Surface {
public:
    TransformNode(std::shared_ptr<Surface> child, const glm::mat4& modelMatrix, int id = -1);

    void setTransform(const glm::mat4& modelMatrix);
    const glm::mat4& getTransform() const { return modelMatrix_; }

    AABB boundingBox() const override { return worldBbox_; }
    bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const override;

private:
    std::shared_ptr<Surface> child_;
    glm::mat4 modelMatrix_{1.0f};
    glm::mat4 invMatrix_{1.0f};
    AABB worldBbox_;
    int id_ = -1;
};

// BVH 트리 노드
class BvhNode : public Surface {
public:
    BvhNode() = default;

    static std::shared_ptr<BvhNode> create(
        std::vector<std::shared_ptr<Surface>>& objects,
        int start,
        int end,
        int axis = 0);

    static std::shared_ptr<BvhNode> create(
        std::vector<std::shared_ptr<Surface>>& objects);

    // 물체가 이동한 뒤 트리 구조는 유지하고 바운딩 박스만 빠르게 재계산
    void refit();

    AABB boundingBox() const override { return bbox_; }
    bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const override;

private:
    std::shared_ptr<Surface> left_;
    std::shared_ptr<Surface> right_;
    AABB bbox_;
};

// model.meshes의 vertices/indices(로컬 좌표)로 삼각형 트리 구축. 삼각형이 없으면 nullptr
std::shared_ptr<BvhNode> buildMeshBVH(const ::Model& model);

} // namespace bvh
