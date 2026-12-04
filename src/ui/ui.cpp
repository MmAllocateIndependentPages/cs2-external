// game ui
#include "ui.h"
#include "../core/memory.h"
#include "../core/dumper.h"
#include "../render/render.h"
#include "../utils/console.h"
#include <cmath>
#include <cstdio>
#include <cstring>

// colors
static const uint32_t COL_ENEMY   = 0xFFFF4444;
static const uint32_t COL_TEAM    = 0xFF44FF44;
static const uint32_t COL_WHITE   = 0xFFFFFFFF;
static const uint32_t COL_BLACK   = 0xFF000000;
static const uint32_t COL_BG      = 0xE0181818;
static const uint32_t COL_ACCENT  = 0xFF6644FF;
static const uint32_t COL_ON      = 0xFF44FF44;
static const uint32_t COL_OFF     = 0xFF444444;
static const uint32_t COL_SLIDER  = 0xFF666666;

// esp
static bool esp_box = true;
static bool esp_name = true;
static bool esp_health = true;
static bool esp_skeleton = true;
static bool esp_snaplines = false;
static bool esp_distance = false;
static bool esp_team_check = true;

// aimbot
static bool aim_enabled = false;
static float aim_fov = 10.f;
static float aim_smooth = 5.f;
static bool aim_sticky = true;
static int aim_key = VK_RBUTTON;
static bool aim_hold = true;
static bool aim_active = false;

// menu
static int menu_x = 50, menu_y = 50;
static int menu_w = 280, menu_h = 320;
static int active_tab = 0;
static bool dragging = false;
static int drag_ox = 0, drag_oy = 0;
static bool prev_lmb = false;
static bool binding_key = false;
static int bind_wait = 0;

// cache
static Player players[64];
static int screen_w = 1920, screen_h = 1080;
static uint64_t sticky_target = 0;

// bone ids
enum Bone {
    PELVIS = 1, SPINE1 = 2, SPINE2 = 4, NECK = 5, HEAD = 7,
    LSHOULDER = 8, LELBOW = 10, LHAND = 11,
    RSHOULDER = 13, RELBOW = 14, RHAND = 15,
    LHIP = 17, LKNEE = 18, LFOOT = 19,
    RHIP = 20, RKNEE = 21, RFOOT = 22
};

// bone links
static const int BONE_PAIRS[][2] = {
    {HEAD, NECK}, {NECK, SPINE2}, {SPINE2, SPINE1}, {SPINE1, PELVIS},
    {SPINE2, LSHOULDER}, {LSHOULDER, LELBOW}, {LELBOW, LHAND},
    {SPINE2, RSHOULDER}, {RSHOULDER, RELBOW}, {RELBOW, RHAND},
    {PELVIS, LHIP}, {LHIP, LKNEE}, {LKNEE, LFOOT},
    {PELVIS, RHIP}, {RHIP, RKNEE}, {RKNEE, RFOOT},
};

// angle calc
static Vec3 CalcAngle(Vec3 src, Vec3 dst) {
    Vec3 d = dst - src;
    float hyp = d.length_2d();
    Vec3 ang;
    ang.x = -atan2f(d.z, hyp) * (180.f / 3.14159265f);
    ang.y = atan2f(d.y, d.x) * (180.f / 3.14159265f);
    ang.z = 0;
    return ang;
}

// fov check
static float GetFov(Vec3 view_ang, Vec3 src, Vec3 dst) {
    Vec3 target = CalcAngle(src, dst);
    Vec3 delta;
    delta.x = target.x - view_ang.x;
    delta.y = target.y - view_ang.y;
    if (delta.y > 180.f) delta.y -= 360.f;
    if (delta.y < -180.f) delta.y += 360.f;
    delta.z = 0;
    return delta.length_2d();
}

// key name
static const char* KeyName(int vk) {
    static char buf[32];
    switch (vk) {
        case VK_LBUTTON: return "LMB";
        case VK_RBUTTON: return "RMB";
        case VK_MBUTTON: return "MMB";
        case VK_XBUTTON1: return "X1";
        case VK_XBUTTON2: return "X2";
        case VK_SHIFT: return "SHIFT";
        case VK_CONTROL: return "CTRL";
        case VK_MENU: return "ALT";
        default:
            if (vk >= 'A' && vk <= 'Z') { buf[0] = (char)vk; buf[1] = 0; return buf; }
            if (vk >= '0' && vk <= '9') { buf[0] = (char)vk; buf[1] = 0; return buf; }
            if (vk >= VK_F1 && vk <= VK_F12) { sprintf(buf, "F%d", vk - VK_F1 + 1); return buf; }
            sprintf(buf, "0x%X", vk);
            return buf;
    }
}

// entity cache
void UI::CacheEntities() {
    uint64_t base = g_off.client_base;
    uint64_t entity_list = g_mem.Read<uint64_t>(base + g_off.dwEntityList);
    uint64_t local_ctrl = g_mem.Read<uint64_t>(base + g_off.dwLocalPlayerController);
    if (!entity_list || !local_ctrl) return;

    uint64_t local_pawn_addr = g_mem.Read<uint64_t>(base + g_off.dwLocalPlayerPawn);
    if (local_pawn_addr)
        local_team = g_mem.Read<int>(local_pawn_addr + g_off.Get("C_BaseEntity::m_iTeamNum"));

    static int cache_count = 0;
    cache_count++;
    int found_count = 0;

    for (int i = 0; i < 64; i++) {
        players[i].valid = false;

        int index = i + 1;
        uint64_t entry = g_mem.Read<uint64_t>(entity_list + 0x8 * ((index & 0x7FFF) >> 9) + 0x10);
        if (!entry) continue;

        uint64_t controller = g_mem.Read<uint64_t>(entry + 0x70 * (index & 0x1FF));
        if (!controller || controller == local_ctrl) continue;

        uint32_t pawn_handle = g_mem.Read<uint32_t>(
            controller + g_off.Get("CCSPlayerController::m_hPlayerPawn"));
        if (!pawn_handle) continue;

        uint64_t entry2 = g_mem.Read<uint64_t>(entity_list + 0x8 * ((pawn_handle & 0x7FFF) >> 9) + 0x10);
        if (!entry2) continue;

        uint64_t pawn = g_mem.Read<uint64_t>(entry2 + 0x70 * (pawn_handle & 0x1FF));
        if (!pawn) continue;

        bool pawn_alive = g_mem.Read<bool>(
            controller + g_off.Get("CCSPlayerController::m_bPawnIsAlive"));
        if (!pawn_alive) continue;

        uint64_t name_addr = controller + g_off.Get("CBasePlayerController::m_iszPlayerName");
        g_mem.ReadRaw(name_addr, players[i].name, 127);
        players[i].name[127] = 0;

        players[i].controller = controller;
        players[i].pawn = pawn;
        players[i].team = g_mem.Read<int>(pawn + g_off.Get("C_BaseEntity::m_iTeamNum"));
        players[i].valid = true;
        found_count++;
    }

    if (cache_count % 5 == 1)
        Con::InfoF("cache: %d players, local_team=%d", found_count, local_team);
}

// update positions
void UI::UpdatePositions() {
    for (int i = 0; i < 64; i++) {
        if (!players[i].valid) continue;
        uint64_t pawn = players[i].pawn;

        players[i].health = g_mem.Read<int>(pawn + g_off.Get("C_BaseEntity::m_iHealth"));
        players[i].alive = players[i].health > 0;
        if (!players[i].alive) continue;

        uint64_t scene_node = g_mem.Read<uint64_t>(pawn + g_off.Get("C_BaseEntity::m_pGameSceneNode"));
        if (!scene_node) { players[i].alive = false; continue; }

        players[i].origin = g_mem.Read<Vec3>(scene_node + g_off.Get("CGameSceneNode::m_vecAbsOrigin"));

        Vec3 view_off = g_mem.Read<Vec3>(pawn + g_off.Get("C_BaseModelEntity::m_vecViewOffset"));
        players[i].head = players[i].origin + view_off;

        players[i].has_bones = false;
        int32_t model_state_off = g_off.Get("CSkeletonInstance::m_modelState");
        if (model_state_off <= 0) model_state_off = 0x170;
        int32_t bone_offset = model_state_off + 0x80;

        uint64_t bone_array = g_mem.Read<uint64_t>(scene_node + bone_offset);
        if (bone_array) {
            for (int b = 0; b < 23; b++)
                players[i].bones[b] = g_mem.Read<Vec3>(bone_array + (uint64_t)b * 32);

            Vec3 head_bone = players[i].bones[HEAD];
            float dist = (head_bone - players[i].origin).length();
            players[i].has_bones = (dist < 200.f && dist > 0.1f);
        }
    }
}

void UI::Init(int w, int h) {
    screen_w = w;
    screen_h = h;
}

// draw esp
void UI::DrawESP(uint32_t* px, int sw, int sh) {
    Mat4 vm = g_mem.Read<Mat4>(g_off.client_base + g_off.dwViewMatrix);

    for (int i = 0; i < 64; i++) {
        if (!players[i].valid || !players[i].alive) continue;
        if (esp_team_check && players[i].team == local_team) continue;

        uint32_t col = (players[i].team == local_team) ? COL_TEAM : COL_ENEMY;
        Vec2 feet_s, head_s;

        if (!Render::WorldToScreen(&vm.m[0][0], (float)sw, (float)sh, players[i].origin, feet_s))
            continue;
        if (!Render::WorldToScreen(&vm.m[0][0], (float)sw, (float)sh, players[i].head, head_s))
            continue;

        float h = feet_s.y - head_s.y;
        head_s.y -= h * 0.1f;
        h = feet_s.y - head_s.y;
        float w = h * 0.4f;
        int bx = (int)(head_s.x - w/2);
        int by = (int)head_s.y;
        int bw = (int)w;
        int bh = (int)h;
        if (bh < 4) continue;

        if (esp_box)
            Render::Rect(px, sw, sh, bx, by, bw, bh, col);

        if (esp_name)
            Render::Text(px, sw, sh, bx, by - 10, players[i].name, COL_WHITE);

        if (esp_health && players[i].health > 0) {
            float pct = players[i].health / 100.f;
            if (pct > 1.f) pct = 1.f;
            int bar_h = (int)(bh * pct);

            uint8_t r = (uint8_t)(255 * (1.f - pct));
            uint8_t g = (uint8_t)(255 * pct);
            uint32_t hcol = 0xFF000000 | (g << 8) | r;

            Render::Fill(px, sw, sh, bx - 5, by, 3, bh, 0xFF222222);
            Render::Fill(px, sw, sh, bx - 5, by + (bh - bar_h), 3, bar_h, hcol);

            char hp[16];
            sprintf(hp, "%d", players[i].health);
            Render::Text(px, sw, sh, bx - 5 - 24, by + (bh - bar_h) - 3, hp, hcol);
        }

        if (esp_skeleton && players[i].has_bones) {
            for (auto& pair : BONE_PAIRS) {
                Vec2 s1, s2;
                if (Render::WorldToScreen(&vm.m[0][0], (float)sw, (float)sh, players[i].bones[pair[0]], s1) &&
                    Render::WorldToScreen(&vm.m[0][0], (float)sw, (float)sh, players[i].bones[pair[1]], s2)) {
                    Render::Line(px, sw, sh, (int)s1.x, (int)s1.y, (int)s2.x, (int)s2.y, col);
                }
            }
        }

        if (esp_snaplines)
            Render::Line(px, sw, sh, sw/2, sh, (int)feet_s.x, (int)feet_s.y, col);

        if (esp_distance) {
            Vec3 local_pos = {};
            uint64_t local_pawn = g_mem.Read<uint64_t>(g_off.client_base + g_off.dwLocalPlayerPawn);
            if (local_pawn) {
                uint64_t ln = g_mem.Read<uint64_t>(local_pawn + g_off.Get("C_BaseEntity::m_pGameSceneNode"));
                if (ln) local_pos = g_mem.Read<Vec3>(ln + g_off.Get("CGameSceneNode::m_vecAbsOrigin"));
            }
            float dist = (players[i].origin - local_pos).length() / 100.f;
            char buf[32];
            sprintf(buf, "%.0fm", dist);
            Render::Text(px, sw, sh, bx, by + bh + 2, buf, COL_WHITE);
        }
    }
}

// mouse aimbot (screen-space)
void UI::RunAimbot() {
    if (!aim_enabled) return;

    bool key_down = GetAsyncKeyState(aim_key) & 0x8000;
    if (aim_hold) {
        if (!key_down) { sticky_target = 0; return; }
    } else {
        static bool prev_key = false;
        if (key_down && !prev_key) aim_active = !aim_active;
        prev_key = key_down;
        if (!aim_active) { sticky_target = 0; return; }
    }

    if (local_team == 0) return;

    // view matrix for w2s
    Mat4 vm = g_mem.Read<Mat4>(g_off.client_base + g_off.dwViewMatrix);
    float cx = screen_w / 2.f;
    float cy = screen_h / 2.f;

    // fov in pixels
    float fov_px = tanf(aim_fov * 3.14159f / 180.f) * cx;
    float best_dist = fov_px;
    int best_idx = -1;

    // sticky lock
    if (aim_sticky && sticky_target) {
        for (int i = 0; i < 64; i++) {
            if (!players[i].valid || !players[i].alive) continue;
            if (players[i].pawn != sticky_target) continue;
            if (esp_team_check && players[i].team == local_team) continue;
            Vec2 s;
            if (!Render::WorldToScreen(&vm.m[0][0], (float)screen_w, (float)screen_h, players[i].head, s))
                break;
            float dist = sqrtf((s.x - cx) * (s.x - cx) + (s.y - cy) * (s.y - cy));
            if (dist <= fov_px) { best_idx = i; best_dist = dist; }
            break;
        }
    }

    // find target
    if (best_idx == -1) {
        for (int i = 0; i < 64; i++) {
            if (!players[i].valid || !players[i].alive) continue;
            if (esp_team_check && players[i].team == local_team) continue;
            Vec2 s;
            if (!Render::WorldToScreen(&vm.m[0][0], (float)screen_w, (float)screen_h, players[i].head, s))
                continue;
            float dist = sqrtf((s.x - cx) * (s.x - cx) + (s.y - cy) * (s.y - cy));
            if (dist < best_dist) { best_dist = dist; best_idx = i; }
        }
    }

    if (best_idx == -1) { sticky_target = 0; return; }
    sticky_target = players[best_idx].pawn;

    // project target head to screen
    Vec2 target_screen;
    if (!Render::WorldToScreen(&vm.m[0][0], (float)screen_w, (float)screen_h, players[best_idx].head, target_screen))
        return;

    // pixel delta from crosshair
    float dx_f = (target_screen.x - cx) / aim_smooth;
    float dy_f = (target_screen.y - cy) / aim_smooth;

    int dx = (int)dx_f;
    int dy = (int)dy_f;

    if (dx == 0 && dy == 0) return;

    mouse_event(MOUSEEVENTF_MOVE, dx, dy, 0, 0);
}

// click helper
static bool ClickInRect(int mx, int my, int x, int y, int w, int h, bool clicked) {
    return clicked && mx >= x && mx < x + w && my >= y && my < y + h;
}

// draw menu
void UI::DrawMenu(uint32_t* px, int sw, int sh) {
    if (aim_enabled) {
        float fov_px = tanf(aim_fov * 3.14159f / 180.f) * (sw / 2.f);
        Render::Circle(px, sw, sh, sw/2, sh/2, (int)fov_px, 0x44FFFFFF);
    }

    if (!menu_open) return;

    POINT cursor;
    GetCursorPos(&cursor);
    int mx = cursor.x, my = cursor.y;
    bool lmb = GetAsyncKeyState(VK_LBUTTON) & 0x8000;
    bool rmb = GetAsyncKeyState(VK_RBUTTON) & 0x8000;
    bool clicked = lmb && !prev_lmb;
    static bool prev_rmb = false;
    bool rclicked = rmb && !prev_rmb;
    prev_rmb = rmb;
    prev_lmb = lmb;

    if (clicked && mx >= menu_x && mx < menu_x + menu_w && my >= menu_y && my < menu_y + 24) {
        dragging = true;
        drag_ox = mx - menu_x;
        drag_oy = my - menu_y;
    }
    if (!lmb) dragging = false;
    if (dragging) { menu_x = mx - drag_ox; menu_y = my - drag_oy; }

    int x = menu_x, y = menu_y;

    Render::Fill(px, sw, sh, x, y, menu_w, menu_h, COL_BG);
    Render::Rect(px, sw, sh, x, y, menu_w, menu_h, COL_ACCENT);
    Render::Fill(px, sw, sh, x+1, y+1, menu_w-2, 22, 0xFF222222);
    Render::Text(px, sw, sh, x + 8, y + 8, "cs2-external", COL_WHITE);

    int ty = y + 26;
    const char* tabs[] = { "ESP", "Aimbot" };
    for (int t = 0; t < 2; t++) {
        int tx = x + 4 + t * 70;
        uint32_t tcol = (t == active_tab) ? COL_ACCENT : COL_OFF;
        Render::Fill(px, sw, sh, tx, ty, 64, 16, tcol);
        Render::Text(px, sw, sh, tx + 4, ty + 5, tabs[t], COL_WHITE);
        if (ClickInRect(mx, my, tx, ty, 64, 16, clicked)) active_tab = t;
    }

    int cy = ty + 22;

    auto Toggle = [&](const char* label, bool& val) {
        uint32_t bcol = val ? COL_ON : COL_OFF;
        Render::Fill(px, sw, sh, x + 8, cy, 12, 12, bcol);
        Render::Text(px, sw, sh, x + 24, cy + 3, label, COL_WHITE);
        if (ClickInRect(mx, my, x + 8, cy, menu_w - 16, 12, clicked)) val = !val;
        cy += 18;
    };

    auto Slider = [&](const char* label, float& val, float min_v, float max_v) {
        Render::Text(px, sw, sh, x + 8, cy + 1, label, COL_WHITE);
        int sx = x + 90, sw2 = menu_w - 100;
        Render::Fill(px, sw, sh, sx, cy + 4, sw2, 6, COL_SLIDER);
        float pct = (val - min_v) / (max_v - min_v);
        int knob_x = sx + (int)(pct * (sw2 - 8));
        Render::Fill(px, sw, sh, knob_x, cy, 8, 12, COL_ACCENT);
        if (lmb && mx >= sx && mx <= sx + sw2 && my >= cy && my <= cy + 14) {
            float new_pct = (float)(mx - sx) / (float)sw2;
            if (new_pct < 0) new_pct = 0;
            if (new_pct > 1) new_pct = 1;
            val = min_v + new_pct * (max_v - min_v);
        }
        char buf[16];
        sprintf(buf, "%.0f", val);
        Render::Text(px, sw, sh, sx + sw2 + 4, cy + 1, buf, COL_WHITE);
        cy += 18;
    };

    if (active_tab == 0) {
        Toggle("Box", esp_box);
        Toggle("Name", esp_name);
        Toggle("Health", esp_health);
        Toggle("Skeleton", esp_skeleton);
        Toggle("Snaplines", esp_snaplines);
        Toggle("Distance", esp_distance);
        Toggle("Team Check", esp_team_check);
    }

    if (active_tab == 1) {
        Toggle("Enable", aim_enabled);
        Slider("FOV", aim_fov, 1.f, 30.f);
        Slider("Smooth", aim_smooth, 1.f, 20.f);
        Toggle("Sticky Aim", aim_sticky);

        Render::Text(px, sw, sh, x + 8, cy + 1, "Key:", COL_WHITE);
        char key_text[32];
        if (binding_key)
            strcpy(key_text, "press a key...");
        else
            sprintf(key_text, "[%s] %s", KeyName(aim_key), aim_hold ? "hold" : "toggle");

        int kx = x + 50;
        Render::Fill(px, sw, sh, kx, cy, menu_w - 58, 14, 0xFF333333);
        Render::Text(px, sw, sh, kx + 4, cy + 4, key_text, COL_WHITE);
        if (ClickInRect(mx, my, kx, cy, menu_w - 58, 14, clicked) && !binding_key) {
            binding_key = true;
            bind_wait = 10;
        }
        if (rclicked && mx >= kx && mx < kx + menu_w - 58 && my >= cy && my < cy + 14)
            aim_hold = !aim_hold;
        cy += 18;
    }

    if (binding_key) {
        if (bind_wait > 0) { bind_wait--; }
        else {
            for (int k = 1; k < 256; k++) {
                if (k == VK_LBUTTON || k == VK_INSERT) continue;
                if (GetAsyncKeyState(k) & 0x8000) {
                    if (k == VK_ESCAPE) { binding_key = false; break; }
                    aim_key = k;
                    binding_key = false;
                    break;
                }
            }
        }
    }
}

// overlay input
void UI::HandleInput(HWND overlay) {
    static bool prev_insert = false;
    bool insert = GetAsyncKeyState(VK_INSERT) & 0x8000;
    if (insert && !prev_insert) {
        menu_open = !menu_open;
        LONG style = GetWindowLong(overlay, GWL_EXSTYLE);
        if (menu_open)
            SetWindowLong(overlay, GWL_EXSTYLE, style & ~WS_EX_TRANSPARENT);
        else
            SetWindowLong(overlay, GWL_EXSTYLE, style | WS_EX_TRANSPARENT);
    }
    prev_insert = insert;
}
