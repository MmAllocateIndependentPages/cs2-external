// memory reader
#include "memory.h"

static uint32_t FindPid(const char* name) {
    uint32_t pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32 pe = { sizeof(pe) };
    if (Process32First(snap, &pe)) {
        do {
            if (!strcmp(name, pe.szExeFile)) { pid = pe.th32ProcessID; break; }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

bool Memory::Attach(const char* name) {
    pid = FindPid(name);
    if (!pid) return false;
    handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, pid);
    return handle != NULL;
}

ModuleInfo Memory::GetModule(const char* name) {
    ModuleInfo info{};
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return info;
    MODULEENTRY32 me = { sizeof(me) };
    if (Module32First(snap, &me)) {
        do {
            if (!_stricmp(name, me.szModule)) {
                info.base = (uint64_t)me.modBaseAddr;
                info.size = me.modBaseSize;
                break;
            }
        } while (Module32Next(snap, &me));
    }
    CloseHandle(snap);
    return info;
}

bool Memory::ReadRaw(uint64_t addr, void* buf, size_t size) {
    SIZE_T read = 0;
    return ReadProcessMemory(handle, (void*)addr, buf, size, &read) && read == size;
}

std::vector<uint8_t> Memory::ReadModule(uint64_t base, size_t size) {
    std::vector<uint8_t> buf(size);
    if (!ReadRaw(base, buf.data(), size))
        buf.clear();
    return buf;
}

std::string Memory::ReadString(uint64_t addr, size_t max_len) {
    std::vector<char> buf(max_len + 1, 0);
    ReadProcessMemory(handle, (void*)addr, buf.data(), max_len, nullptr);
    buf[max_len] = 0;
    return std::string(buf.data());
}
