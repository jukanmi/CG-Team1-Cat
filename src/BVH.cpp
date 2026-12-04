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

bool AABB::overlaps(const AABB& other) const {
    // 세 축 모두에서 구간이 겹쳐야 겹침
    return min.x <= other.max.x && max.x >= other.min.x
        && min.y <= other.max.y && max.y >= other.min.y
        && min.z <= other.max.z && max.z >= other.min.z;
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
    return true;
}

// ---------------- BvhNode (삼각형 트리, 로컬 좌표) ----------------

BvhNode* BvhNode::create(std::vector<Triangle*>& tris) {
    return create(tris, 0, static_cast<int>(tris.size()));
}

BvhNode* BvhNode::create(std::vector<Triangle*>& tris, int start, int end) {
    int n = end - start;
    if (n <= 0) {
        return nullptr;
    }
    BvhNode* node = new BvhNode();

    if (n == 1) {
        node->tri_ = tris[start];
        node->bbox_ = node->tri_->boundingBox();
        return node;
    }

    AABB total;
    for (int i = start; i < end; ++i) {
        total = AABB::combine(total, tris[i]->boundingBox());
    }

    // 가장 긴 축의 중심 기준으로 둘로 나눔. 한쪽이 비면 개수로 반씩
    int axis = total.longestAxis();
    float m = total.center(axis);
    auto midIt = std::partition(tris.begin() + start, tris.begin() + end,
        [axis, m](const Triangle* tri) { return tri->boundingBox().center(axis) < m; });
    int mid = static_cast<int>(midIt - tris.begin());
    if (mid == start || mid == end) {
        mid = start + n / 2;
    }

    node->left_ = create(tris, start, mid);
    node->right_ = create(tris, mid, end);
    node->bbox_ = AABB::combine(node->left_->boundingBox(), node->right_->boundingBox());
    return node;
}

bool BvhNode::hit(const Ray& r, float t0, float t1, HitRecord& rec) const {
    if (!bbox_.hit(r, t0, t1)) {
        return false;
    }
    if (tri_) {
        return tri_->hit(r, t0, t1, rec);
    }

    HitRecord lrec;
    bool leftHit = (left_ != nullptr) && left_->hit(r, t0, t1, lrec);

    // 왼쪽에서 맞았다면 오른쪽은 lrec.t보다 가까운 것만 찾음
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

BvhNode* buildMeshBVH(const Model& model) {
    std::vector<Triangle*> tris;
    for (const TriMesh& mesh : model.meshes) {
        for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
            const glm::vec4& a = mesh.vertices[mesh.indices[i]];
            const glm::vec4& b = mesh.vertices[mesh.indices[i + 1]];
            const glm::vec4& c = mesh.vertices[mesh.indices[i + 2]];
            tris.push_back(new Triangle(glm::vec3(a), glm::vec3(b), glm::vec3(c)));
        }
    }
    return BvhNode::create(tris);
}

// ---------------- BVH (Model 단위 상위 트리, 인덱스 기반) ----------------

int BVH::add(const Model* model) {
    items_.push_back(Item{model, buildMeshBVH(*model)});
    return static_cast<int>(items_.size()) - 1;
}

void BVH::clear() {
    for (Item& item : items_) {
        delete item.mesh;
    }
    items_.clear();
    nodes_.clear();
}

AABB BVH::worldBox(int i) const {
    const Item& item = items_[i];
    if (!item.mesh) {
        return AABB{};   // 빈 박스 (min > max) → 레이가 절대 안 맞음
    }
    return AABB::transform(item.mesh->boundingBox(), item.model->transform);
}

void BVH::build() {
    nodes_.clear();
    if (items_.empty()) {
        return;
    }
    std::vector<int> idx(items_.size());
    for (int i = 0; i < size(); ++i) {
        idx[i] = i;
    }
    buildNode(idx, 0, size());
}

int BVH::buildNode(std::vector<int>& idx, int start, int end) {
    int self = static_cast<int>(nodes_.size());
    nodes_.push_back(Node{});   // 자식보다 먼저 추가 → refit에서 뒤에서부터 계산 가능

    int n = end - start;
    if (n == 1) {
        nodes_[self].item = idx[start];
        nodes_[self].box = worldBox(idx[start]);
        return self;
    }

    // 월드 박스를 한 번씩만 계산해 두고 분할에 사용
    std::vector<AABB> boxes(items_.size());
    AABB total;
    for (int i = start; i < end; ++i) {
        boxes[idx[i]] = worldBox(idx[i]);
        total = AABB::combine(total, boxes[idx[i]]);
    }

    // 가장 긴 축의 중심 기준으로 둘로 나눔. 한쪽이 비면 개수로 반씩
    int axis = total.longestAxis();
    float m = total.center(axis);
    auto midIt = std::partition(idx.begin() + start, idx.begin() + end,
        [&](int i) { return boxes[i].center(axis) < m; });
    int mid = static_cast<int>(midIt - idx.begin());
    if (mid == start || mid == end) {
        mid = start + n / 2;
    }

    int left = buildNode(idx, start, mid);
    int right = buildNode(idx, mid, end);   // push_back으로 nodes_가 재할당될 수 있으니 참조는 여기서 새로 잡음
    nodes_[self].left = left;
    nodes_[self].right = right;
    nodes_[self].box = AABB::combine(nodes_[left].box, nodes_[right].box);
    return self;
}

void BVH::refit() {
    // 자식은 항상 부모보다 뒤 인덱스 → 뒤에서부터 계산하면 자식이 먼저 갱신됨
    for (int i = static_cast<int>(nodes_.size()) - 1; i >= 0; --i) {
        Node& node = nodes_[i];
        if (node.item >= 0) {
            node.box = worldBox(node.item);
        } else {
            node.box = AABB::combine(nodes_[node.left].box, nodes_[node.right].box);
        }
    }
}

void BVH::query(int i, std::vector<int>& out) const {
    out.clear();
    if (nodes_.empty() || i < 0 || i >= size() || !items_[i].mesh) {
        return;   // 트리가 없거나, 삼각형 없는 item은 아무와도 충돌 안 함
    }

    AABB box = worldBox(i);
    std::vector<int> stack{0};
    while (!stack.empty()) {
        const Node& node = nodes_[stack.back()];
        stack.pop_back();
        if (!node.box.overlaps(box)) {
            continue;   // 이 노드 아래 전부 안 겹침
        }
        if (node.item < 0) {
            stack.push_back(node.left);
            stack.push_back(node.right);
        } else if (node.item != i) {
            out.push_back(node.item);
        }
    }
}

int BVH::hit(const Ray& r, float t0, float t1, HitRecord& rec) const {
    int best = -1;
    float closest = t1;   // 맞을 때마다 줄여서 더 먼 노드는 박스 검사에서 탈락

    std::vector<int> stack;
    if (!nodes_.empty()) {
        stack.push_back(0);
    }
    while (!stack.empty()) {
        const Node& node = nodes_[stack.back()];
        stack.pop_back();
        if (!node.box.hit(r, t0, closest)) {
            continue;
        }
        if (node.item < 0) {
            stack.push_back(node.left);
            stack.push_back(node.right);
            continue;
        }

        const Item& item = items_[node.item];
        if (!item.mesh) {
            continue;
        }

        // 레이를 Model 로컬로 옮겨 삼각형 트리에 쏨
        // dir은 정규화하지 않음 → 로컬 t = 월드 t (closest를 그대로 비교 가능)
        const glm::mat4& model = item.model->transform;
        glm::mat4 inv = glm::inverse(model);
        Ray local;
        local.origin = transformPoint(inv, r.origin);
        local.dir = glm::mat3(inv) * r.dir;

        HitRecord tmp;
        if (item.mesh->hit(local, t0, closest, tmp)) {
            closest = tmp.t;
            rec.t = tmp.t;
            rec.point = transformPoint(model, tmp.point);
            // 법선은 역전치 행렬의 상위 3x3으로 변환
            rec.normal = safeNormalize(glm::transpose(glm::mat3(inv)) * tmp.normal);
            best = node.item;
        }
    }
    return best;
}

} // namespace bvh
