// offset dumper
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

// runtime offsets
struct Offsets {
    // global rvas
    uint32_t dwEntityList = 0;
    uint32_t dwLocalPlayerController = 0;
    uint32_t dwLocalPlayerPawn = 0;
    uint32_t dwViewMatrix = 0;
    uint32_t dwGlobalVars = 0;
    uint32_t dwCSGOInput = 0;
    uint32_t dwViewAngles = 0;
    uint32_t dwGameRules = 0;
    uint32_t dwPrediction = 0;
    uint32_t dwGameEntitySystem = 0;

    // module bases
    uint64_t client_base = 0;
    uint64_t engine_base = 0;

    // schema offsets
    std::unordered_map<std::string, int32_t> schema;

    // lookup
    int32_t Get(const std::string& key) const {
        auto it = schema.find(key);
        return (it != schema.end()) ? it->second : 0;
    }
};

bool DumpOffsets(Offsets& off);

inline Offsets g_off;
