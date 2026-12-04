// pattern scanner
#pragma once
#include <vector>
#include <cstdint>

namespace Scanner {
    size_t FindPattern(const std::vector<uint8_t>& data, const char* pattern);
    uint32_t ResolveRip(const std::vector<uint8_t>& data, size_t match_offset, int rip_pos);
    uint32_t ReadU32(const std::vector<uint8_t>& data, size_t match_offset, int pos);
}
