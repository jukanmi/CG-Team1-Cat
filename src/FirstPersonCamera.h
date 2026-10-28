#pragma once

// [역할] FirstPersonCamera: WASD + 마우스로 걸어다니는 1인칭 시점을 제공한다
// 1인칭 카메라 (WASD + 마우스)
// - position, yaw, pitch, 이동 속도, 마우스 감도
// - getViewMatrix() / getProjMatrix(): ArcballCamera와 같은 형태
// - processKeyboard(dir, dt), processMouse(dx, dy)
// - 이동 시 BVH로 충돌 검사 (벽/전시대 통과 방지)
