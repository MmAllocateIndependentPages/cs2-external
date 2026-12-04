// ansi console
#pragma once
#include <windows.h>
#include <cstdio>

namespace Con {
    inline void Init() {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        GetConsoleMode(h, &mode);
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    inline void Ok(const char* msg) { printf("\033[32m[+]\033[0m %s\n", msg); }
    inline void Info(const char* msg) { printf("\033[36m[*]\033[0m %s\n", msg); }
    inline void Warn(const char* msg) { printf("\033[33m[!]\033[0m %s\n", msg); }
    inline void Err(const char* msg) { printf("\033[31m[-]\033[0m %s\n", msg); }

    template<typename... A>
    void OkF(const char* f, A... a) { printf("\033[32m[+]\033[0m "); printf(f, a...); printf("\n"); }
    template<typename... A>
    void InfoF(const char* f, A... a) { printf("\033[36m[*]\033[0m "); printf(f, a...); printf("\n"); }
    template<typename... A>
    void WarnF(const char* f, A... a) { printf("\033[33m[!]\033[0m "); printf(f, a...); printf("\n"); }
}
