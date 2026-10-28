#pragma once

// [역할] Config: 창 크기·제목 등 전역 설정값을 모아둔다
// window size (updated by framebuffer_size_callback)
// C++17 inline variable: one shared instance across all .cpp files
inline int SCR_WIDTH = 800;
inline int SCR_HEIGHT = 800;

constexpr const char* WINDOW_TITLE = "Museum";
