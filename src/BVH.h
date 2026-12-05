#pragma once

// [역할] BVH: 삼각형/동물을 경계 볼륨 트리로 묶어 레이 교차(피킹)를 빠르게 한다
// 구조: BVH(Model 단위 월드 AABB, 리프 = items 인덱스) → BvhNode(Model 1개의 삼각형들, 로컬) → Triangle
// - 삼각형 트리는 Model마다 로컬 좌표로 add() 때 1번만 구축
// - 레이는 BVH가 inverse(model->transform)으로 로컬로 옮겨서 삼각형 트리에 넘김
// - 동물이 움직이면 model.transform 바꾼 뒤 BVH::refit() (또는 build()로 트리 재구성)
// - 소유권: BVH가 삼각형 트리(mesh)를 소유. Model은 가리키기만 함. BvhNode는 자식/삼각형을 소유하고 소멸자에서 delete

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

class Model; // buildMeshBVH용 (정의는 BVH.cpp에서 include)

namespace bvh {

struct Ray {
    glm::vec3 origin{0.0f};
    glm::vec3 dir{0.0f};

    glm::vec3 at(float t) const { return origin + dir * t; }
};

struct HitRecord {
    float t = std::numeric_limits<float>::max();
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f};
};

struct AABB {
    glm::vec3 min{ std::numeric_limits<float>::max()};
    glm::vec3 max{-std::numeric_limits<float>::max()};

    AABB() = default;
    AABB(const glm::vec3& minVal, const glm::vec3& maxVal) : min(minVal), max(maxVal) {}

    bool hit(const Ray& r, float t0, float t1) const;
    bool overlaps(const AABB& other) const;   // 두 박스가 겹치면 true (면이 닿기만 해도 겹침)
    float center(int axis) const;
    int longestAxis() const;

    static AABB combine(const AABB& a, const AABB& b);
    static AABB transform(const AABB& localBox, const glm::mat4& matrix);
};

// 삼각형 1개 (모델 로컬 좌표)
class Triangle {
public:
    Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2);

    AABB boundingBox() const { return bbox_; }
    bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const; // Moller-Trumbore

    // 삼각형-삼각형 교차 (SAT, 분리축 17개). 면/모서리/꼭짓점이 닿기만 해도 true
    // otherToThis: other의 정점을 이 삼각형 좌표계로 옮기는 행렬 (같은 좌표계면 단위행렬)
    bool intersects(const Triangle& other, const glm::mat4& otherToThis = glm::mat4(1.0f)) const;

    // 삼각형-AABB 교차 (SAT, 분리축 13개). 닿기만 해도 true
    // toBox: 이 삼각형 정점을 box 좌표계로 옮기는 행렬 (예: model.transform → 월드 박스)
    bool intersects(const AABB& box, const glm::mat4& toBox = glm::mat4(1.0f)) const;

private:
    glm::vec3 v0_, v1_, v2_;
    glm::vec3 normal_;
    AABB bbox_;
};


// 삼각형 트리 노드 (Model 1개, 로컬 좌표)
// - 내부 노드: left_, right_ (tri_ = nullptr)
// - 리프: tri_ 1개 (left_ = right_ = nullptr)
class BvhNode {
public:
    BvhNode() = default;
    ~BvhNode() { delete left_; delete right_; delete tri_; }
    BvhNode(const BvhNode&) = delete;            // 복사하면 이중 delete
    BvhNode& operator=(const BvhNode&) = delete;

    // tris의 소유권을 넘겨받음 (반환된 노드를 delete하면 tris도 해제). tris가 비면 nullptr
    static BvhNode* create(std::vector<Triangle*>& tris, int start, int end);
    static BvhNode* create(std::vector<Triangle*>& tris);

    AABB boundingBox() const { return bbox_; }
    bool hit(const Ray& r, float t0, float t1, HitRecord& rec) const; // 로컬 레이 기준

    // 삼각형 트리끼리 교차 (닿는 삼각형 쌍이 하나라도 있으면 true, 찾는 즉시 종료)
    // otherToThis: other의 로컬 좌표를 이 트리의 로컬 좌표로 옮기는 행렬
    //   (예: inverse(this쪽 model.transform) * other쪽 model.transform)
    // 노드 쌍의 박스가 안 겹치면 그 아래는 건너뛰고, 둘 다 리프면 Triangle::intersects
    bool intersects(const BvhNode& other, const glm::mat4& otherToThis) const;

    // 삼각형 트리와 AABB 교차 (닿는 삼각형이 하나라도 있으면 true)
    // toBox: 이 트리의 로컬 좌표를 box 좌표계로 옮기는 행렬 (예: model.transform)
    bool intersects(const AABB& box, const glm::mat4& toBox) const;

private:
    BvhNode* left_ = nullptr;
    BvhNode* right_ = nullptr;
    Triangle* tri_ = nullptr;
    AABB bbox_;
};

// model.meshes의 vertices/indices(로컬 좌표)로 삼각형 트리 구축. 삼각형이 없으면 nullptr
// 반환값은 호출한 쪽이 소유
BvhNode* buildMeshBVH(const Model& model);

// Model 단위 상위 트리 (인덱스 기반)
// - items: Model마다 1개 (Model 포인터 + 삼각형 트리). 인덱스 = add() 순서 (= animals 인덱스로 맞춰 쓸 것)
// - nodes: 트리 노드 배열, 자식/리프는 전부 인덱스. 재빌드는 nodes만 다시 만들고 items는 그대로
// - 주의: Model 포인터를 들고 있으므로 add 이후 animals vector가 재할당되면 안 됨
class BVH {
public:
    BVH() = default;
    ~BVH() { clear(); }
    BVH(const BVH&) = delete;            // mesh 이중 delete 방지
    BVH& operator=(const BVH&) = delete;

    int add(const Model* model);       // 삼각형 트리를 만들어 보관, 인덱스 반환. 다 넣은 뒤 build()
    const Model* get(int i) const { return items_[i].model; }
    int indexOf(const Model* model) const; // model의 item 인덱스, 없으면 -1 (선형 검색)
    int size() const { return static_cast<int>(items_.size()); }
    void clear();                        // mesh delete + 트리·지형 비움 (Model은 지우지 않음)

    // 지형(바닥, 전시대, 벽 등): 움직이지 않는 월드 AABB 목록. 피킹 대상 아님, 충돌만
    // 선형 검색 (개수가 적다는 가정). 닿기만 해도 충돌이므로, 위에 올라서는 면은 살짝 아래로 둘 것
    void addTerrain(const AABB& box) { terrain_.push_back(box); }
    const std::vector<AABB>& terrain() const { return terrain_; }

    void build();                        // 현재 model->transform 기준으로 트리를 처음부터 다시 만듦 (items는 유지)
    void refit();                        // 트리 모양은 그대로, 박스만 다시 계산

    // 가장 가까운 item 인덱스, 없으면 -1. rec에 교차 정보 (월드 좌표)
    int hit(const Ray& r, float t0, float t1, HitRecord& rec) const;

    // items_[i]의 월드 AABB와 겹치는 다른 item 인덱스를 out에 담음 (자기 자신 제외, out은 비우고 시작)
    // 충돌 후보 찾기용 (broad phase). 호출 전에 refit()/build()로 박스가 최신이어야 함
    void query(int i, std::vector<int>& out) const;

    // items_[i]가 지형 또는 다른 item과 삼각형 단위로 닿아 있으면 true
    // 지형: 박스 겹침 → 삼각형 트리 vs 박스 / item: query로 후보 → 삼각형 트리 쌍 검사
    // 호출 전에 refit()/build()로 박스가 최신이어야 함
    bool collides(int i) const;

    // 월드 AABB(예: 플레이어 박스)가 지형과 겹치거나 item과 삼각형 단위로 닿아 있으면 true
    // 호출 전에 박스가 최신이어야 함
    bool collides(const AABB& box) const;

private:
    struct Item {
        const Model* model = nullptr; // 가리키기만 함 (delete 금지)
        BvhNode* mesh = nullptr;        // BVH가 소유. 삼각형 없으면 nullptr (절대 안 맞음)
    };

    struct Node {
        AABB box;
        int left = -1, right = -1;  // 내부 노드: 자식 노드 인덱스
        int item = -1;              // 리프: items_ 인덱스 (리프면 >= 0)
    };

    std::vector<Item> items_;
    std::vector<Node> nodes_;       // nodes_[0] = 루트. 자식은 항상 부모보다 뒤에 있음
    std::vector<AABB> terrain_;     // 지형 박스 (월드, 고정)

    AABB worldBox(int i) const;     // items_[i]의 월드 AABB (mesh 로컬 박스를 model->transform으로 변환)
    int buildNode(std::vector<int>& idx, int start, int end); // idx[start, end)로 노드 생성, 노드 인덱스 반환
};

} // namespace bvh
