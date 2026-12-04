// renderer
#pragma once
#include <windows.h>
#include <cstdint>
#include "../core/types.h"

namespace Render {
    void Begin(int w, int h, uint32_t* pixels);
    void End(HWND hwnd, int w, int h, uint32_t* pixels);
    void Rect(uint32_t* px, int sw, int sh, int x, int y, int w, int h, uint32_t col);
    void Fill(uint32_t* px, int sw, int sh, int x, int y, int w, int h, uint32_t col);
    void Line(uint32_t* px, int sw, int sh, int x0, int y0, int x1, int y1, uint32_t col);
    void Text(uint32_t* px, int sw, int sh, int x, int y, const char* str, uint32_t col);
    void Circle(uint32_t* px, int sw, int sh, int cx, int cy, int r, uint32_t col);
    bool WorldToScreen(const float vm[16], float sw, float sh, Vec3 world, Vec2& screen);
}
