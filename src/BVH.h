#pragma once

// [역할] BVH: 삼각형 경계 볼륨 트리로 레이 교차(피킹)와 충돌 검사를 빠르게 한다
// BVH (Bounding Volume Hierarchy)
// - Model의 원본 정점/인덱스로 삼각형 AABB 트리 구축
// - BVH::raycast(origin, dir): 피킹용 레이-삼각형 교차 (가장 가까운 t 반환)
// - 카메라 충돌 처리용 AABB/구 교차 검사
