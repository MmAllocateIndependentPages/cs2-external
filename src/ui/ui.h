// game ui
#pragma once
#include <windows.h>
#include <cstdint>
#include "../core/types.h"
#include "../core/dumper.h"

struct Player {
    bool valid = false;
    bool alive = false;
    int health = 0;
    int team = 0;
    char name[128] = {};
    Vec3 origin = {};
    Vec3 head = {};
    Vec3 bones[28] = {};
    bool has_bones = false;
    uint64_t controller = 0;
    uint64_t pawn = 0;
};

namespace UI {
    void Init(int w, int h);
    void CacheEntities();
    void UpdatePositions();
    void DrawESP(uint32_t* px, int sw, int sh);
    void DrawMenu(uint32_t* px, int sw, int sh);
    void RunAimbot();
    void HandleInput(HWND overlay);

    inline bool menu_open = true;
    inline int local_team = 0;
}
