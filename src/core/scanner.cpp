// pattern scanner
#include "scanner.h"
#include <cstring>

namespace Scanner {

// parse pattern
static void ParsePattern(const char* pattern, std::vector<uint8_t>& bytes, std::vector<bool>& mask) {
    const char* p = pattern;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        if (*p == '?') {
            bytes.push_back(0);
            mask.push_back(false);
            p++;
            if (*p == '?') p++;
        } else {
            char hex[3] = { p[0], p[1], 0 };
            bytes.push_back((uint8_t)strtoul(hex, nullptr, 16));
            mask.push_back(true);
            p += 2;
        }
    }
}

// find pattern
size_t FindPattern(const std::vector<uint8_t>& data, const char* pattern) {
    std::vector<uint8_t> pat_bytes;
    std::vector<bool> pat_mask;
    ParsePattern(pattern, pat_bytes, pat_mask);

    size_t pat_len = pat_bytes.size();
    if (pat_len == 0 || data.size() < pat_len) return (size_t)-1;

    for (size_t i = 0; i <= data.size() - pat_len; i++) {
        bool found = true;
        for (size_t j = 0; j < pat_len; j++) {
            if (pat_mask[j] && data[i + j] != pat_bytes[j]) {
                found = false;
                break;
            }
        }
        if (found) return i;
    }
    return (size_t)-1;
}

// resolve rip
uint32_t ResolveRip(const std::vector<uint8_t>& data, size_t match_offset, int rip_pos) {
    size_t addr = match_offset + rip_pos;
    if (addr + 4 > data.size()) return 0;
    int32_t rel = *(int32_t*)&data[addr];
    return (uint32_t)(addr + 4 + rel);
}

// read u32
uint32_t ReadU32(const std::vector<uint8_t>& data, size_t match_offset, int pos) {
    size_t addr = match_offset + pos;
    if (addr + 4 > data.size()) return 0;
    return *(uint32_t*)&data[addr];
}

}
