// [역할] BVH: 삼각형/동물을 경계 볼륨 트리로 묶어 레이 교차(피킹)를 빠르게 한다

#include "BVH.h"
#include "Model.h"

namespace bvh {

static glm::vec3 safeNormalize(const glm::vec3& v) {
    float len = glm::length(v);
    return (len > 0.0f) ? (v / len) : glm::vec3(0.0f);
}

static glm::vec3 transformPoint(const glm::mat4& mat, const glm::vec3& p) {
    glm::vec4 tp = mat * glm::vec4(p, 1.0f);
    if (std::abs(tp.w) > 1e-8f && tp.w != 1.0f) {
        return glm::vec3(tp) / tp.w;
    }
    return glm::vec3(tp);
}

// ---------------- AABB ----------------

bool AABB::hit(const Ray& r, float t0, float t1) const {
    for (int a = 0; a < 3; ++a) {
        float d = r.dir[a];
        if (std::abs(d) < 1e-8f) {
            // 광선이 해당 축과 평행하면 박스 범위 밖일 때 즉시 탈락
            if (r.origin[a] < min[a] || r.origin[a] > max[a]) {
                return false;
            }
            continue;
        }

        float invD = 1.0f / d;
        float tMin = (min[a] - r.origin[a]) * invD;
        float tMax = (max[a] - r.origin[a]) * invD;
        if (invD < 0.0f) {
            std::swap(tMin, tMax);
        }

        t0 = std::max(t0, tMin);
        t1 = std::min(t1, tMax);
        if (t1 < t0) { // 두께 0인 박스(축에 평행한 납작한 삼각형)도 통과하게 < 사용
            return false;
        }
    }
    return true;
}

float AABB::center(int axis) const {
    return 0.5f * (min[axis] + max[axis]);
}

int AABB::longestAxis() const {
    float dx = max.x - min.x;
    float dy = max.y - min.y;
    float dz = max.z - min.z;
    if (dx >= dy && dx >= dz) return 0;
    return (dy >= dz) ? 1 : 2;
}

AABB AABB::combine(const AABB& a, const AABB& b) {
    return {glm::min(a.min, b.min), glm::max(a.max, b.max)};
}

AABB AABB::transform(const AABB& localBox, const glm::mat4& matrix) {
    AABB result;
    for (int ix = 0; ix < 2; ++ix) {
        for (int iy = 0; iy < 2; ++iy) {
            for (int iz = 0; iz < 2; ++iz) {
                glm::vec3 corner{
                    ix ? localBox.max.x : localBox.min.x,
                    iy ? localBox.max.y : localBox.min.y,
                    iz ? localBox.max.z : localBox.min.z
                };
                glm::vec3 p = transformPoint(matrix, corner);
                result.min = glm::min(result.min, p);
                result.max = glm::max(result.max, p);
            }
        }
    }
    return result;
}

// ---------------- Triangle ----------------

Triangle::Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2)
    : v0_(v0), v1_(v1), v2_(v2) {
    normal_ = safeNormalize(glm::cross(v1 - v0, v2 - v0));
    bbox_ = AABB(glm::min(v0, glm::min(v1, v2)), glm::max(v0, glm::max(v1, v2)));
}

bool Triangle::hit(const Ray& r, float t0, float t1, HitRecord& rec) const {
    glm::vec3 e1 = v1_ - v0_;
    glm::vec3 e2 = v2_ - v0_;
    glm::vec3 p = glm::cross(r.dir, e2);
    float det = glm::dot(e1, p);
    if (std::abs(det) < 1e-12f) return false; // 레이와 평면이 평행

    float invDet = 1.0f / det;
    glm::vec3 s = r.origin - v0_;
    float u = glm::dot(s, p) * invDet;
    if (u < 0.0f || u > 1.0f) return false;

    glm::vec3 q = glm::cross(s, e1);
    float v = glm::dot(r.dir, q) * invDet;
    if (v < 0.0f || u + v > 1.0f) return false;

    float t = glm::dot(e2, q) * invDet;
    if (t <= t0 || t >= t1) return false;

    rec.t = t;
    rec.point = r.at(t);
    rec.normal = normal_;
    rec.object = this;
    return true;
}

// ---------------- TransformNode ----------------

TransformNode::TransformNode(std::shared_ptr<Surface> child, const glm::mat4& modelMatrix, int id)
    : child_(std::move(child)), id_(id) {
    setTransform(modelMatrix);
}

void TransformNode::setTransform(const glm::mat4& modelMatrix) {
    modelMatrix_ = modelMatrix;
    invMatrix_ = glm::inverse(modelMatrix);
    if (child_) {
        worldBbox_ = AABB::transform(child_->boundingBox(), modelMatrix_);
    }
}

bool TransformNode::hit(const Ray& r, float t0, float t1, HitRecord& rec) const {
    if (!child_ || !worldBbox_.hit(r, t0, t1)) {
        return false;
    }

    Ray localRay;
    localRay.origin = transformPoint(invMatrix_, r.origin);
    localRay.dir = glm::mat3(invMatrix_) * r.dir;

    if (!child_->hit(localRay, t0, t1, rec)) {
        return false;
    }

    rec.point = transformPoint(modelMatrix_, rec.point);
    // 법선 벡터는 역전치 행렬의 상위 3x3 부분을 곱해 변환
    rec.normal = safeNormalize(glm::transpose(glm::mat3(invMatrix_)) * rec.normal);
    rec.id = id_;
    return true;
}

// ---------------- BvhNode ----------------

std::shared_ptr<BvhNode> BvhNode::create(std::vector<std::shared_ptr<Surface>>& objects) {
    if (objects.empty()) {
        return nullptr;
    }

    AABB totalBox;
    for (const auto& obj : objects) {
        totalBox = AABB::combine(totalBox, obj->boundingBox());
    }
    return create(objects, 0, static_cast<int>(objects.size()), totalBox.longestAxis());
}

std::shared_ptr<BvhNode> BvhNode::create(
    std::vector<std::shared_ptr<Surface>>& objects,
    int start,
    int end,
    int axis) {

    auto node = std::make_shared<BvhNode>();
    int n = end - start;
    if (n <= 0) {
        return nullptr;
    }

    if (n == 1) {
        node->left_ = objects[start];
        node->right_ = nullptr;
        node->bbox_ = node->left_->boundingBox();
        return node;
    }

    if (n == 2) {
        node->left_ = objects[start];
        node->right_ = objects[start + 1];
        node->bbox_ = AABB::combine(node->left_->boundingBox(), node->right_->boundingBox());
        return node;
    }

    AABB totalBox;
    for (int i = start; i < end; ++i) {
        totalBox = AABB::combine(totalBox, objects[i]->boundingBox());
    }

    float m = totalBox.center(axis);
    auto midIt = std::partition(objects.begin() + start, objects.begin() + end,
        [axis, m](const std::shared_ptr<Surface>& obj) {
            return obj->boundingBox().center(axis) < m;
        });

    int mid = static_cast<int>(midIt - objects.begin());
    if (mid == start || mid == end) {
        mid = start + n / 2;
    }

    int newAxis = totalBox.longestAxis();
    node->left_ = create(objects, start, mid, newAxis);
    node->right_ = create(objects, mid, end, newAxis);
    node->bbox_ = AABB::combine(node->left_->boundingBox(), node->right_->boundingBox());

    return node;
}

void BvhNode::refit() {
    if (!left_ && !right_) {
        return;
    }

    if (auto leftBvh = std::dynamic_pointer_cast<BvhNode>(left_)) {
        leftBvh->refit();
    }
    if (auto rightBvh = std::dynamic_pointer_cast<BvhNode>(right_)) {
        rightBvh->refit();
    }

    if (left_ && right_) {
        bbox_ = AABB::combine(left_->boundingBox(), right_->boundingBox());
    } else if (left_) {
        bbox_ = left_->boundingBox();
    } else {
        bbox_ = right_->boundingBox();
    }
}

bool BvhNode::hit(const Ray& r, float t0, float t1, HitRecord& rec) const {
    if (!bbox_.hit(r, t0, t1)) {
        return false;
    }

    HitRecord lrec;
    bool leftHit = (left_ != nullptr) && left_->hit(r, t0, t1, lrec);

    // 왼쪽에서 충돌했다면 오른쪽 탐색 범위를 lrec.t까지로 좁혀 가속화
    float maxT = leftHit ? lrec.t : t1;
    HitRecord rrec;
    bool rightHit = (right_ != nullptr) && right_->hit(r, t0, maxT, rrec);

    if (rightHit) {
        rec = rrec;
        return true;
    }
    if (leftHit) {
        rec = lrec;
        return true;
    }
    return false;
}

// ---------------- Mesh ----------------

std::shared_ptr<BvhNode> buildMeshBVH(const ::Model& model) {
    std::vector<std::shared_ptr<Surface>> tris;
    for (const TriMesh& mesh : model.meshes) {
        for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const glm::vec4& a = mesh.vertices[mesh.indices[i]];
            const glm::vec4& b = mesh.vertices[mesh.indices[i + 1]];
            const glm::vec4& c = mesh.vertices[mesh.indices[i + 2]];
            tris.push_back(std::make_shared<Triangle>(
                glm::vec3(a), glm::vec3(b), glm::vec3(c)));
        }
    }
    return BvhNode::create(tris);
}

} // namespace bvh
