// offset dumper
#include "dumper.h"
#include "memory.h"
#include "scanner.h"
#include "../utils/console.h"
#include <set>

// source 2 structs
struct UtlVector {
    int32_t count;
    int32_t pad;
    uint64_t data;
};

// schema offsets
static const int SCHEMA_SYSTEM_TYPE_SCOPES = 0x190;
static const int TYPE_SCOPE_NAME = 0x8;
static const int TYPE_SCOPE_CLASS_BINDINGS = 0x560;

// utltshash layout
static const int POOL_BLOCKS_ALLOCATED = 0x0C;
static const int POOL_PEAK_ALLOCATED = 0x10;
static const int POOL_FREE_LIST_HEAD = 0x20;
static const int BUCKET_SIZE = 0x18;
static const int BUCKET_FIRST_UNCOMMITTED = 0x10;
static const int HASH_BUCKET_START = 0x60;
static const int HASH_BUCKET_COUNT = 256;

// hash node layout
static const int FIXED_DATA_NEXT = 0x08;
static const int FIXED_DATA_DATA = 0x10;
static const int BLOB_NEXT = 0x00;
static const int BLOB_DATA = 0x10;

// class binding layout
static const int CLASS_NAME = 0x08;
static const int CLASS_MODULE = 0x18;
static const int CLASS_FIELD_COUNT = 0x24;
static const int CLASS_FIELDS = 0x30;

// field layout
static const int FIELD_SIZE = 0x20;
static const int FIELD_NAME = 0x00;
static const int FIELD_OFFSET = 0x10;

// pattern defs
struct PatternDef {
    const char* name;
    const char* module_name;
    const char* pattern;
    int rip_pos;
    bool is_raw;
};

// client.dll patterns
static PatternDef g_patterns[] = {
    { "dwEntityList", "client.dll",
      "48 89 0D ? ? ? ? E9 ? ? ? ? CC", 3, false },
    { "dwLocalPlayerController", "client.dll",
      "48 8B 05 ? ? ? ? 41 89 BE", 3, false },
    { "dwGlobalVars", "client.dll",
      "48 89 15 ? ? ? ? 48 89 42", 3, false },
    { "dwViewMatrix", "client.dll",
      "48 8D 0D ? ? ? ? 48 C1 E0 06", 3, false },
    { "dwCSGOInput", "client.dll",
      "48 89 05 ? ? ? ? 0F 57 C0 0F 11 05", 3, false },
    { "dwGameRules", "client.dll",
      "F6 C1 01 0F 85 ? ? ? ? 4C 8B 05 ? ? ? ? 4D 85", 12, false },
    { "dwPrediction", "client.dll",
      "48 8D 05 ? ? ? ? C3 CC CC CC CC CC CC CC CC 40 53 56 41 54", 3, false },
    { "dwGameEntitySystem", "client.dll",
      "48 8B 1D ? ? ? ? 48 89 1D ? ? ? ? 4C 63 B3", 3, false },
};

// derived patterns
struct DerivedDef {
    const char* name;
    const char* base_name;
    const char* module_name;
    const char* pattern;
    int u32_pos;
};

static DerivedDef g_derived[] = {
    { "dwViewAngles", "dwCSGOInput", "client.dll",
      "F2 42 0F 10 84 28 ? ? ? ?", 6 },
    { "dwLocalPlayerPawn", "dwPrediction", "client.dll",
      "4C 39 B6 ? ? ? ? 74 ? 44 88 BE", 3 },
};

// scan globals
static bool ScanGlobalOffsets(Offsets& off) {
    ModuleInfo client = g_mem.GetModule("client.dll");
    ModuleInfo engine = g_mem.GetModule("engine2.dll");
    if (!client.base || !engine.base) {
        Con::Err("failed to find modules");
        return false;
    }

    off.client_base = client.base;
    off.engine_base = engine.base;

    auto client_data = g_mem.ReadModule(client.base, client.size);
    if (client_data.empty()) {
        Con::Err("failed to read client.dll");
        return false;
    }

    Con::InfoF("client.dll: 0x%llX (%zu bytes)", client.base, client.size);
    Con::InfoF("engine2.dll: 0x%llX", engine.base);

    std::unordered_map<std::string, uint32_t> found;
    for (auto& p : g_patterns) {
        if (strcmp(p.module_name, "client.dll") != 0) continue;

        size_t match = Scanner::FindPattern(client_data, p.pattern);
        if (match == (size_t)-1) {
            Con::WarnF("pattern miss: %s", p.name);
            continue;
        }

        uint32_t rva;
        if (p.is_raw)
            rva = Scanner::ReadU32(client_data, match, p.rip_pos);
        else
            rva = Scanner::ResolveRip(client_data, match, p.rip_pos);

        found[p.name] = rva;
        Con::OkF("  %s = 0x%X", p.name, rva);
    }

    // derived offsets
    for (auto& d : g_derived) {
        auto base_it = found.find(d.base_name);
        if (base_it == found.end()) {
            Con::WarnF("derived miss: %s (no base %s)", d.name, d.base_name);
            continue;
        }

        size_t match = Scanner::FindPattern(client_data, d.pattern);
        if (match == (size_t)-1) {
            Con::WarnF("pattern miss: %s", d.name);
            continue;
        }

        uint32_t raw = Scanner::ReadU32(client_data, match, d.u32_pos);
        uint32_t final_rva = base_it->second + raw;
        found[d.name] = final_rva;
        Con::OkF("  %s = 0x%X (base 0x%X + 0x%X)", d.name, final_rva, base_it->second, raw);
    }

    // store results
    if (found.count("dwEntityList")) off.dwEntityList = found["dwEntityList"];
    if (found.count("dwLocalPlayerController")) off.dwLocalPlayerController = found["dwLocalPlayerController"];
    if (found.count("dwLocalPlayerPawn")) off.dwLocalPlayerPawn = found["dwLocalPlayerPawn"];
    if (found.count("dwViewMatrix")) off.dwViewMatrix = found["dwViewMatrix"];
    if (found.count("dwGlobalVars")) off.dwGlobalVars = found["dwGlobalVars"];
    if (found.count("dwCSGOInput")) off.dwCSGOInput = found["dwCSGOInput"];
    if (found.count("dwViewAngles")) off.dwViewAngles = found["dwViewAngles"];
    if (found.count("dwGameRules")) off.dwGameRules = found["dwGameRules"];
    if (found.count("dwPrediction")) off.dwPrediction = found["dwPrediction"];
    if (found.count("dwGameEntitySystem")) off.dwGameEntitySystem = found["dwGameEntitySystem"];

    return off.dwEntityList && off.dwLocalPlayerController && off.dwViewMatrix;
}

// walk hash table
static std::vector<uint64_t> WalkUtlTsHash(uint64_t hash_base) {
    std::vector<uint64_t> ptrs;
    std::set<uint64_t> seen;

    int32_t blocks_alloc = g_mem.Read<int32_t>(hash_base + POOL_BLOCKS_ALLOCATED);
    int32_t peak_alloc = g_mem.Read<int32_t>(hash_base + POOL_PEAK_ALLOCATED);

    // walk buckets
    for (int i = 0; i < HASH_BUCKET_COUNT; i++) {
        uint64_t bucket_addr = hash_base + HASH_BUCKET_START + (uint64_t)i * BUCKET_SIZE;

        for (int list = 0; list < 2; list++) {
            int offset = (list == 0) ? 0x10 : 0x08;
            uint64_t node = g_mem.Read<uint64_t>(bucket_addr + offset);

            int safety = 0;
            while (node && safety < 4096) {
                uint64_t data = g_mem.Read<uint64_t>(node + FIXED_DATA_DATA);
                if (data && seen.insert(data).second)
                    ptrs.push_back(data);
                node = g_mem.Read<uint64_t>(node + FIXED_DATA_NEXT);
                safety++;
            }
        }
    }

    // walk free list
    uint64_t blob = g_mem.Read<uint64_t>(hash_base + POOL_FREE_LIST_HEAD);
    int safety = 0;
    while (blob && safety < 4096) {
        uint64_t data = g_mem.Read<uint64_t>(blob + BLOB_DATA);
        if (data && seen.insert(data).second)
            ptrs.push_back(data);
        if ((int)ptrs.size() >= blocks_alloc + peak_alloc) break;
        blob = g_mem.Read<uint64_t>(blob + BLOB_NEXT);
        safety++;
    }

    return ptrs;
}

// dump schema
static bool DumpSchemaOffsets(Offsets& off) {
    ModuleInfo schema_mod = g_mem.GetModule("schemasystem.dll");
    if (!schema_mod.base) {
        Con::Err("schemasystem.dll not found");
        return false;
    }

    auto schema_data = g_mem.ReadModule(schema_mod.base, schema_mod.size);
    if (schema_data.empty()) {
        Con::Err("failed to read schemasystem.dll");
        return false;
    }

    size_t match = Scanner::FindPattern(schema_data, "4C 8D 35 ? ? ? ? 0F 28 45");
    if (match == (size_t)-1) {
        Con::Err("schema system pattern miss");
        return false;
    }

    uint32_t schema_rva = Scanner::ResolveRip(schema_data, match, 3);
    uint64_t schema_system = schema_mod.base + schema_rva;
    Con::OkF("schema system: 0x%llX", schema_system);

    UtlVector type_scopes = g_mem.Read<UtlVector>(schema_system + SCHEMA_SYSTEM_TYPE_SCOPES);
    Con::InfoF("type scopes: %d", type_scopes.count);

    if (type_scopes.count <= 0 || type_scopes.count > 64) {
        Con::Err("invalid type scope count");
        return false;
    }

    int total_classes = 0;
    int total_fields = 0;

    for (int s = 0; s < type_scopes.count; s++) {
        uint64_t scope_ptr = g_mem.Read<uint64_t>(type_scopes.data + s * 8);
        if (!scope_ptr) continue;

        char scope_name[256] = {};
        g_mem.ReadRaw(scope_ptr + TYPE_SCOPE_NAME, scope_name, 255);

        uint64_t hash_base = scope_ptr + TYPE_SCOPE_CLASS_BINDINGS;
        auto class_ptrs = WalkUtlTsHash(hash_base);

        int32_t dbg_alloc = g_mem.Read<int32_t>(hash_base + POOL_BLOCKS_ALLOCATED);
        Con::InfoF("  scope '%s': %zu ptrs (pool alloc=%d)", scope_name, class_ptrs.size(), dbg_alloc);
        if (class_ptrs.empty()) continue;

        for (uint64_t class_ptr : class_ptrs) {
            uint64_t name_ptr = g_mem.Read<uint64_t>(class_ptr + CLASS_NAME);
            if (!name_ptr) continue;
            std::string class_name = g_mem.ReadString(name_ptr);
            if (class_name.empty()) continue;

            int16_t field_count = g_mem.Read<int16_t>(class_ptr + CLASS_FIELD_COUNT);
            uint64_t fields_ptr = g_mem.Read<uint64_t>(class_ptr + CLASS_FIELDS);
            if (field_count <= 0 || !fields_ptr) continue;

            total_classes++;

            for (int f = 0; f < field_count; f++) {
                uint64_t field_addr = fields_ptr + (uint64_t)f * FIELD_SIZE;
                uint64_t field_name_ptr = g_mem.Read<uint64_t>(field_addr + FIELD_NAME);
                if (!field_name_ptr) continue;

                std::string field_name = g_mem.ReadString(field_name_ptr);
                int32_t field_offset = g_mem.Read<int32_t>(field_addr + FIELD_OFFSET);

                std::string key = class_name + "::" + field_name;
                off.schema[key] = field_offset;
                total_fields++;
            }
        }
    }

    Con::OkF("dumped %d classes, %d fields", total_classes, total_fields);

    const char* important[] = {
        "C_BaseEntity::m_iHealth",
        "C_BaseEntity::m_iTeamNum",
        "C_BaseEntity::m_lifeState",
        "C_BaseEntity::m_pGameSceneNode",
        "C_BaseEntity::m_fFlags",
        "CBasePlayerController::m_iszPlayerName",
        "CCSPlayerController::m_bPawnIsAlive",
        "CCSPlayerController::m_hPlayerPawn",
        "CGameSceneNode::m_vecAbsOrigin",
        "C_BaseModelEntity::m_vecViewOffset",
    };

    Con::Info("key offsets:");
    for (auto& k : important) {
        auto it = off.schema.find(k);
        if (it != off.schema.end())
            Con::OkF("  %s = 0x%X", k, it->second);
        else
            Con::WarnF("  %s = NOT FOUND", k);
    }

    return total_fields > 0;
}

// entry
bool DumpOffsets(Offsets& off) {
    Con::Info("scanning globals...");
    bool globals_ok = ScanGlobalOffsets(off);

    Con::Info("walking schema...");
    bool schema_ok = DumpSchemaOffsets(off);

    if (!globals_ok) Con::Err("some globals missing");
    if (!schema_ok) Con::Err("schema dump failed");

    return globals_ok && schema_ok;
}
