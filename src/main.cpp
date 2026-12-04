// entry point
#include <windows.h>
#include <cstdio>
#include "core/memory.h"
#include "core/dumper.h"
#include "render/render.h"
#include "ui/ui.h"
#include "utils/console.h"

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProc(hwnd, msg, wp, lp);
}

int main() {
    Con::Init();
    SetConsoleTitleA("cs2-external");
    printf("\n  cs2-external\n\n");

    // attach
    Con::Info("waiting for cs2.exe...");
    while (!g_mem.Attach("cs2.exe"))
        Sleep(1000);
    Con::Ok("attached to cs2.exe");

    // modules
    Con::Info("waiting for modules...");
    while (!g_mem.GetModule("client.dll").base || !g_mem.GetModule("schemasystem.dll").base)
        Sleep(1000);
    Con::Ok("modules loaded");

    // dump
    Con::Info("dumping offsets...");
    if (!DumpOffsets(g_off))
        Con::Err("offset dump failed, some features may not work");
    Con::Ok("offset dump complete");

    // game window
    HWND game_hwnd = NULL;
    Con::Info("waiting for cs2 window...");
    while (!game_hwnd) {
        game_hwnd = FindWindowA(NULL, "Counter-Strike 2");
        if (!game_hwnd) Sleep(500);
    }

    RECT game_rect;
    GetWindowRect(game_hwnd, &game_rect);
    int sw = game_rect.right - game_rect.left;
    int sh = game_rect.bottom - game_rect.top;
    Con::InfoF("window: %dx%d", sw, sh);

    // overlay
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "cs2overlay";
    RegisterClassA(&wc);

    HWND overlay = CreateWindowExA(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        "cs2overlay", NULL, WS_POPUP,
        game_rect.left, game_rect.top, sw, sh,
        NULL, NULL, wc.hInstance, NULL);

    ShowWindow(overlay, SW_SHOW);
    uint32_t* pixels = new uint32_t[sw * sh];

    UI::Init(sw, sh);
    Con::Ok("overlay ready, INSERT = menu, END = exit");

    DWORD last_cache = 0;
    MSG msg;

    while (true) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (GetAsyncKeyState(VK_END) & 0x8000) break;
        UI::HandleInput(overlay);

        // follow window
        RECT new_rect;
        GetWindowRect(game_hwnd, &new_rect);
        if (new_rect.left != game_rect.left || new_rect.top != game_rect.top) {
            game_rect = new_rect;
            SetWindowPos(overlay, HWND_TOPMOST, game_rect.left, game_rect.top, 0, 0, SWP_NOSIZE);
        }

        // cache entities
        DWORD now = GetTickCount();
        if (now - last_cache > 2000) {
            UI::CacheEntities();
            last_cache = now;
        }

        UI::UpdatePositions();

        Render::Begin(sw, sh, pixels);
        UI::DrawESP(pixels, sw, sh);
        UI::RunAimbot();
        UI::DrawMenu(pixels, sw, sh);
        Render::End(overlay, sw, sh, pixels);

        Sleep(1);
    }

    delete[] pixels;
    Con::Info("exiting...");
    DestroyWindow(overlay);
    return 0;
}
