#pragma once

// [역할] Grass: 풀잎 메쉬를 절차적으로 만들고 인스턴싱으로 수천 개를 그린다
// 절차적 풀밭
// - 풀잎 메쉬 하나를 코드로 생성 (가늘고 휘어진 삼각형 몇 개)
// - 수천 개 인스턴스 위치/회전/크기를 랜덤 생성 → instance VBO
// - glDrawElementsInstanced로 한 번에 렌더 (grass 셰이더)
// - 바람 흔들림은 셰이더에서 time uniform으로
