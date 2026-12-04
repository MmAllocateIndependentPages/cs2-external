// memory reader
#pragma once
#include <windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <vector>
#include <string>

struct ModuleInfo {
    uint64_t base = 0;
    size_t size = 0;
};

class Memory {
public:
    bool Attach(const char* name);
    ModuleInfo GetModule(const char* name);

    template <typename T>
    T Read(uint64_t addr) {
        T val{};
        ReadProcessMemory(handle, (void*)addr, &val, sizeof(T), nullptr);
        return val;
    }

    template <typename T>
    bool Write(uint64_t addr, const T& val) {
        return WriteProcessMemory(handle, (void*)addr, &val, sizeof(T), nullptr);
    }

    bool ReadRaw(uint64_t addr, void* buf, size_t size);
    std::vector<uint8_t> ReadModule(uint64_t base, size_t size);
    std::string ReadString(uint64_t addr, size_t max_len = 128);

    HANDLE handle = NULL;
    uint32_t pid = 0;
};

inline Memory g_mem;
