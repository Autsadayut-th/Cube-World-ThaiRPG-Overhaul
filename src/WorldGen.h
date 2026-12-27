// ThaiRPG Overhaul v3.4 — World Generation Customization ([WorldGen] in LevelPoints.ini)
// Hooks World::GetRegionBiomeType (0x2B9080), World::GetZoneStructureHeight (0x35EA0),
// and CWSDK 7.3 OnZoneGenerated (vt[5]) for extra monster spawns.
#pragma once

enum {
    BIOME_PLAINS      = 0,
    BIOME_OCEAN       = 1,
    BIOME_HILLS       = 2,
    BIOME_WOODLANDS   = 3,
    BIOME_JUNGLE      = 4,
    BIOME_DARKWOODS   = 5,
    BIOME_SNOWFOREST  = 6,
    BIOME_MOUNTAINS   = 7,
    BIOME_WETLANDS    = 8,
    BIOME_DESERT      = 9,
    BIOME_SAVANNAH    = 10,
    BIOME_SNOWLANDS   = 11,
    BIOME_DEADLANDS   = 12,
    BIOME_FIRELANDS   = 13,

    WG_BIOME_VANILLA  = 0, // Normal game biomes (still respects NoOcean)
    WG_BIOME_RING_RPG = 1, // Biomes progress with Zone Danger Ring 0..5+
    WG_BIOME_LUSH     = 2, // Green fantasy (Plains/Woodlands/Hills/Jungle/SnowForest)
    WG_BIOME_DARK     = 3, // Dark & Volcanic (Darkwoods/Deadlands/Firelands/Mountains)
    WG_BIOME_FROZEN   = 4, // Frozen Peaks (SnowForest/Snowlands/Mountains)
    WG_BIOME_COUNT    = 5
};

typedef struct {
    unsigned enableWorldGen;    // 0=off (vanilla), 1=on
    unsigned noOcean;           // 0=allow ocean, 1=replace Ocean with land biome
    unsigned unrestrictedSpawn; // 0=vanilla spawn biomes only, 1=unlock all biomes for new world spawn (0x2D1291)
    unsigned biomeMode;         // 0..4 (WG_BIOME_*)
    unsigned terrainScalePct;   // 75, 100, 125, 150
    unsigned extraMobSpawns;    // 0..4 extra hostile spawn points per new zone
    unsigned worldSeed;         // 0=game default, >0=custom/randomized seed
    unsigned autoRandomSeed;    // 0=keep seed, 1=auto-roll fresh seed on every game launch
} WorldGenConfig;

static WorldGenConfig wgCfg;
static volatile LONG g_wgHomeValid, g_wgHomeX, g_wgHomeY, g_wgMpClientBypass;
static volatile LONG g_wgInMenu, g_wgCellActive, g_wgCellOriginX, g_wgCellOriginY, g_wgCellRadius;
static int g_biomeHookReady, g_terrainHookReady, g_spawnUnlockReady;

static void wgSetActiveCellBounds(unsigned cellId, int ox, int oy, int radius){
    if(cellId > 0u){
        InterlockedExchange(&g_wgCellOriginX, (LONG)ox);
        InterlockedExchange(&g_wgCellOriginY, (LONG)oy);
        InterlockedExchange(&g_wgCellRadius,  (LONG)(radius > 0 ? radius : 240));
        InterlockedExchange(&g_wgCellActive,  1);
    }else{
        InterlockedExchange(&g_wgCellActive,  0);
    }
}

static int wgInActiveCell(int rx, int ry){
    if(!g_wgCellActive) return 1;
    int64_t dx = (int64_t)rx - (int64_t)g_wgCellOriginX; if(dx < 0) dx = -dx;
    int64_t dy = (int64_t)ry - (int64_t)g_wgCellOriginY; if(dy < 0) dy = -dy;
    int64_t rad = (int64_t)(g_wgCellRadius > 0 ? g_wgCellRadius : 240);
    return (dx < rad && dy < rad) ? 1 : 0;
}

static void initWorldGenDefaults(WorldGenConfig *c){
    memset(c, 0, sizeof *c);
    c->enableWorldGen    = 0;
    c->noOcean           = 0;
    c->unrestrictedSpawn = 0;
    c->biomeMode         = WG_BIOME_VANILLA;
    c->terrainScalePct   = 100;
    c->extraMobSpawns    = 0;
    c->worldSeed         = 0;
    c->autoRandomSeed    = 0;
}

static unsigned generateRandomWorldSeed(void){
    static unsigned counter;
    unsigned r = 0;
    if(rand_s(&r) != 0 || r == 0){
        ULONGLONG t = GetTickCount64();
        r = (unsigned)(t ^ (t >> 17) ^ (++counter * 2654435761u));
    }
    return 100000u + (r % 89999999u); // Clean 6..8 digit seed (100000..90099998)
}

static unsigned sanitizeTerrainScale(unsigned v){
    if(v == 0)   return 100;
    if(v <= 85)  return 75;
    if(v <= 112) return 100;
    if(v <= 137) return 125;
    return 150;
}

static void loadWorldGenConfig(const wchar_t *ini){
    initWorldGenDefaults(&wgCfg);
    if(!ini || !ini[0]) return;
    wgCfg.enableWorldGen    = cfgReadOrWrite(ini, L"WorldGen", L"EnableWorldGen",    wgCfg.enableWorldGen,    1);
    wgCfg.noOcean           = cfgReadOrWrite(ini, L"WorldGen", L"NoOcean",           wgCfg.noOcean,           1);
    wgCfg.unrestrictedSpawn = cfgReadOrWrite(ini, L"WorldGen", L"UnrestrictedSpawn", wgCfg.unrestrictedSpawn, 1);
    wgCfg.biomeMode         = cfgReadOrWrite(ini, L"WorldGen", L"BiomeMode",         wgCfg.biomeMode,         WG_BIOME_COUNT - 1);
    wgCfg.terrainScalePct   = sanitizeTerrainScale(cfgReadOrWrite(ini, L"WorldGen", L"TerrainScalePct", wgCfg.terrainScalePct, 150));
    wgCfg.extraMobSpawns    = cfgReadOrWrite(ini, L"WorldGen", L"ExtraMobSpawns",    wgCfg.extraMobSpawns,    4);
    wgCfg.worldSeed         = cfgReadOrWrite(ini, L"WorldGen", L"WorldSeed",         wgCfg.worldSeed,         999999999u);
    wgCfg.autoRandomSeed    = cfgReadOrWrite(ini, L"WorldGen", L"AutoRandomSeed",    wgCfg.autoRandomSeed,    1);
}

static int saveWorldGenConfig(const wchar_t *ini, const WorldGenConfig *c){
    if(!ini || !ini[0] || !c) return 0;
    wchar_t b[24];
    int ok = 1;
    swprintf(b, 24, L"%u", c->enableWorldGen ? 1u : 0u);
    ok &= WritePrivateProfileStringW(L"WorldGen", L"EnableWorldGen", b, ini) != 0;
    swprintf(b, 24, L"%u", c->noOcean ? 1u : 0u);
    ok &= WritePrivateProfileStringW(L"WorldGen", L"NoOcean", b, ini) != 0;
    swprintf(b, 24, L"%u", c->unrestrictedSpawn ? 1u : 0u);
    ok &= WritePrivateProfileStringW(L"WorldGen", L"UnrestrictedSpawn", b, ini) != 0;
    swprintf(b, 24, L"%u", min(c->biomeMode, (unsigned)(WG_BIOME_COUNT - 1)));
    ok &= WritePrivateProfileStringW(L"WorldGen", L"BiomeMode", b, ini) != 0;
    swprintf(b, 24, L"%u", sanitizeTerrainScale(c->terrainScalePct));
    ok &= WritePrivateProfileStringW(L"WorldGen", L"TerrainScalePct", b, ini) != 0;
    swprintf(b, 24, L"%u", min(c->extraMobSpawns, 4u));
    ok &= WritePrivateProfileStringW(L"WorldGen", L"ExtraMobSpawns", b, ini) != 0;
    swprintf(b, 24, L"%u", min(c->worldSeed, 999999999u));
    ok &= WritePrivateProfileStringW(L"WorldGen", L"WorldSeed", b, ini) != 0;
    swprintf(b, 24, L"%u", c->autoRandomSeed ? 1u : 0u);
    ok &= WritePrivateProfileStringW(L"WorldGen", L"AutoRandomSeed", b, ini) != 0;
    return ok;
}

static const wchar_t *biomeNameTh(int b){
    static const wchar_t *names[14] = {
        L"ทุ่งหญ้า (Plains)",      L"มหาสมุทร (Ocean)",      L"เนินเขา (Hills)",
        L"ป่าเขียว (Woodlands)",   L"ป่าดงดิบ (Jungle)",     L"ป่ามืด (Darkwoods)",
        L"ป่าหิมะ (SnowForest)",   L"ภูเขาสูง (Mountains)",  L"บึงชื้น (Wetlands)",
        L"ทะเลทราย (Desert)",      L"สะวันนา (Savannah)",    L"แดนหิมะ (Snowlands)",
        L"แดนคนตาย (Deadlands)",   L"แดนเพลิง (Firelands)"
    };
    if(b < 0 || b >= 14) return L"ไม่ทราบ";
    return names[b];
}

static const wchar_t *wgBiomeModeLabel(unsigned mode){
    switch(mode){
        case WG_BIOME_RING_RPG: return L"เรียงตามโซน Ring 0–5+";
        case WG_BIOME_LUSH:     return L"ป่าเขียวและทุ่งหญ้า";
        case WG_BIOME_DARK:     return L"แดนมืดและภูเขาไฟ";
        case WG_BIOME_FROZEN:   return L"หิมะและภูเขาสูง";
        default:                return L"ปกติ (ตามตัวเกม)";
    }
}

static const wchar_t *wgTerrainLabel(unsigned pct){
    switch(sanitizeTerrainScale(pct)){
        case 75:  return L"75% (ราบเรียบ)";
        case 125: return L"125% (ภูเขาสูง)";
        case 150: return L"150% (อลังการ)";
        default:  return L"100% (ปกติ)";
    }
}

static unsigned wgHash2D(int x, int y, unsigned salt){
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + salt * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static void wgSeedOffset(unsigned seed, int *outRx, int *outRy){
    if(!seed){
        if(outRx) *outRx = 0;
        if(outRy) *outRy = 0;
        return;
    }
    unsigned hx = wgHash2D((int)seed, 17, 0x53454544u);
    unsigned hy = wgHash2D((int)seed, 91, 0x53454544u);
    if(outRx) *outRx = (int)(hx % 4001u) - 2000;
    if(outRy) *outRy = (int)(hy % 4001u) - 2000;
}

static int resolveWorldBiome(int origBiome, int rx, int ry, int hasHome, int hx, int hy){
    if(!wgCfg.enableWorldGen || g_wgMpClientBypass) return origBiome;
    unsigned h = wgHash2D(rx, ry, 0x54525047u ^ (wgCfg.worldSeed * 2654435761u));

    if(wgCfg.biomeMode == WG_BIOME_VANILLA){
        if(wgCfg.noOcean && origBiome == BIOME_OCEAN){
            static const int landPool[5] = {BIOME_PLAINS, BIOME_HILLS, BIOME_WOODLANDS, BIOME_JUNGLE, BIOME_SAVANNAH};
            return landPool[h % 5];
        }
        return origBiome;
    }
    if(wgCfg.biomeMode == WG_BIOME_RING_RPG){
        unsigned ring = hasHome ? calcZoneRing(rx, ry, hx, hy) : 0u;
        if(!wgCfg.noOcean && origBiome == BIOME_OCEAN && ring >= 1 && (h % 4 == 0)){
            return BIOME_OCEAN;
        }
        if(ring == 0){
            static const int r0[3] = {BIOME_PLAINS, BIOME_WOODLANDS, BIOME_HILLS};
            return r0[h % 3];
        }
        if(ring == 1){
            static const int r1[4] = {BIOME_WOODLANDS, BIOME_JUNGLE, BIOME_SAVANNAH, BIOME_WETLANDS};
            return r1[h % 4];
        }
        if(ring == 2){
            static const int r2[3] = {BIOME_DESERT, BIOME_SNOWFOREST, BIOME_MOUNTAINS};
            return r2[h % 3];
        }
        if(ring == 3){
            static const int r3[3] = {BIOME_DARKWOODS, BIOME_SNOWLANDS, BIOME_MOUNTAINS};
            return r3[h % 3];
        }
        if(ring == 4){
            static const int r4[2] = {BIOME_DARKWOODS, BIOME_DEADLANDS};
            return r4[h % 2];
        }
        static const int r5[2] = {BIOME_FIRELANDS, BIOME_DEADLANDS};
        return r5[h % 2];
    }
    if(wgCfg.biomeMode == WG_BIOME_LUSH){
        if(!wgCfg.noOcean && origBiome == BIOME_OCEAN && (h % 5 == 0)) return BIOME_OCEAN;
        static const int lush[5] = {BIOME_PLAINS, BIOME_HILLS, BIOME_WOODLANDS, BIOME_JUNGLE, BIOME_SNOWFOREST};
        return lush[h % 5];
    }
    if(wgCfg.biomeMode == WG_BIOME_DARK){
        static const int dark[4] = {BIOME_DARKWOODS, BIOME_DEADLANDS, BIOME_FIRELANDS, BIOME_MOUNTAINS};
        return dark[h % 4];
    }
    // WG_BIOME_FROZEN
    static const int frozen[3] = {BIOME_SNOWFOREST, BIOME_SNOWLANDS, BIOME_MOUNTAINS};
    return frozen[h % 3];
}

static float scaleTerrainHeight(float h){
    if(!wgCfg.enableWorldGen || g_wgMpClientBypass) return h;
    unsigned pct = sanitizeTerrainScale(wgCfg.terrainScalePct);
    if(pct == 100 || !(h > 0.0f)) return h;
    float scaled = h * (pct * 0.01f);
    if(scaled > 220.0f) scaled = 220.0f;
    return scaled;
}

// ============================================================
// Safe x64 Prologue Decoder & Near-Trampoline Installer for WorldGen
// ============================================================
static size_t wgDecodeModRM(const BYTE *code, size_t idx, size_t maxLen, int *outRipDispOff){
    if(idx >= maxLen) return 0;
    BYTE modrm = code[idx++];
    BYTE mod = (BYTE)((modrm >> 6) & 3);
    BYTE rm  = (BYTE)(modrm & 7);
    if(mod == 3) return idx;
    if(rm == 4){
        if(idx >= maxLen) return 0;
        BYTE sib = code[idx++];
        if(mod == 0 && (sib & 7) == 5){
            if(idx + 4 > maxLen) return 0;
            return idx + 4;
        }
    }
    if(mod == 0){
        if(rm == 5){
            if(idx + 4 > maxLen) return 0;
            if(outRipDispOff) *outRipDispOff = (int)idx;
            return idx + 4;
        }
        return idx;
    }
    if(mod == 1){
        if(idx + 1 > maxLen) return 0;
        return idx + 1;
    }
    // mod == 2
    if(idx + 4 > maxLen) return 0;
    return idx + 4;
}

static size_t wgDecodeInstr(const BYTE *code, size_t maxLen, int *outRipDispOff){
    if(outRipDispOff) *outRipDispOff = -1;
    if(!code || maxLen == 0) return 0;
    size_t idx = 0;
    int has66 = 0, rexW = 0;
    // Legacy prefixes (up to 4)
    for(int p = 0; p < 4 && idx < maxLen; p++){
        BYTE b = code[idx];
        if(b == 0x66){ has66 = 1; idx++; continue; }
        if(b == 0x67 || b == 0xF2 || b == 0xF3 || b == 0x2E || b == 0x3E){ idx++; continue; }
        break;
    }
    // Optional REX prefix
    if(idx < maxLen && code[idx] >= 0x40 && code[idx] <= 0x4F){
        rexW = (code[idx] & 0x08) != 0;
        idx++;
    }
    if(idx >= maxLen) return 0;
    BYTE op = code[idx++];

    // Single-byte push/pop/nop
    if((op >= 0x50 && op <= 0x5F) || op == 0x90) return idx;
    // push imm8 / imm32
    if(op == 0x6A) return (idx + 1 <= maxLen) ? idx + 1 : 0;
    if(op == 0x68){ size_t imm = (has66 && !rexW) ? 2 : 4; return (idx + imm <= maxLen) ? idx + imm : 0; }
    // mov r8, imm8
    if(op >= 0xB0 && op <= 0xB7) return (idx + 1 <= maxLen) ? idx + 1 : 0;
    // mov r16/32/64, imm
    if(op >= 0xB8 && op <= 0xBF){
        size_t imm = rexW ? 8 : (has66 ? 2 : 4);
        return (idx + imm <= maxLen) ? idx + imm : 0;
    }
    // ALU al, imm8 / eax, imm32
    if((op <= 0x3C && (op & 7) == 4) || op == 0xA8) return (idx + 1 <= maxLen) ? idx + 1 : 0;
    if((op <= 0x3D && (op & 7) == 5) || op == 0xA9){
        size_t imm = (has66 && !rexW) ? 2 : 4;
        return (idx + imm <= maxLen) ? idx + imm : 0;
    }

    // Two-byte 0F opcodes (non-branch only)
    if(op == 0x0F){
        if(idx >= maxLen) return 0;
        BYTE op2 = code[idx++];
        int hasModRM = 0;
        size_t imm = 0;
        if((op2 >= 0x10 && op2 <= 0x17) || op2 == 0x1F ||
           (op2 >= 0x28 && op2 <= 0x2F) || (op2 >= 0x40 && op2 <= 0x4F) ||
           (op2 >= 0x51 && op2 <= 0x5F) || (op2 >= 0x90 && op2 <= 0x9F) ||
           op2 == 0x6E || op2 == 0x6F || op2 == 0x7E || op2 == 0x7F ||
           op2 == 0xAF || op2 == 0xB6 || op2 == 0xB7 || op2 == 0xBE || op2 == 0xBF ||
           op2 == 0xD6){
            hasModRM = 1;
        }else if(op2 == 0x70 || op2 == 0xBA || op2 == 0xC2 || op2 == 0xC6){
            hasModRM = 1; imm = 1;
        }
        if(!hasModRM) return 0;
        size_t after = wgDecodeModRM(code, idx, maxLen, outRipDispOff);
        if(!after || after + imm > maxLen) return 0;
        return after + imm;
    }

    // Standard 1-byte ModRM opcodes (non-branch only)
    int hasModRM = 0;
    size_t imm = 0;
    if((op <= 0x3B && (op & 7) <= 3) || op == 0x63 ||
       (op >= 0x84 && op <= 0x8B) || op == 0x8D ||
       (op >= 0xD0 && op <= 0xD3)){
        hasModRM = 1;
    }else if(op == 0x6B || op == 0x80 || op == 0x83 || op == 0xC0 || op == 0xC1 || op == 0xC6){
        hasModRM = 1; imm = 1;
    }else if(op == 0x69 || op == 0x81 || op == 0xC7){
        hasModRM = 1; imm = (has66 && !rexW) ? 2 : 4;
    }else if(op == 0xF6 || op == 0xF7){
        if(idx >= maxLen) return 0;
        BYTE reg = (BYTE)((code[idx] >> 3) & 7);
        hasModRM = 1;
        if(reg == 0 || reg == 1) imm = (op == 0xF6) ? 1 : ((has66 && !rexW) ? 2 : 4);
    }else if(op == 0xFE || op == 0xFF){
        if(idx >= maxLen) return 0;
        BYTE reg = (BYTE)((code[idx] >> 3) & 7);
        // Only allow inc(0), dec(1), push(6); reject indirect call/jmp (2..5)
        if(reg != 0 && reg != 1 && !(op == 0xFF && reg == 6)) return 0;
        hasModRM = 1;
    }
    if(!hasModRM) return 0;
    size_t after = wgDecodeModRM(code, idx, maxLen, outRipDispOff);
    if(!after || after + imm > maxLen) return 0;
    return after + imm;
}

static size_t wgDecodePrologueEx(const BYTE *code, size_t minBytes, int allowRip,
                                 int *ripDispOffs, int *ripInstrEnds, int maxRips, int *outRipCount){
    size_t pos = 0;
    int rCnt = 0;
    while(pos < minBytes && pos < 32){
        int relDisp = -1;
        size_t len = wgDecodeInstr(code + pos, 32 - pos, &relDisp);
        if(len == 0) break;
        if(relDisp >= 0){
            if(!allowRip || rCnt >= maxRips) break;
            if(ripDispOffs)  ripDispOffs[rCnt]  = (int)(pos + (size_t)relDisp);
            if(ripInstrEnds) ripInstrEnds[rCnt] = (int)(pos + len);
            rCnt++;
        }
        pos += len;
    }
    if(outRipCount) *outRipCount = rCnt;
    return pos;
}

static size_t wgDecodePrologueLen(const BYTE *code, size_t minBytes){
    return wgDecodePrologueEx(code, minBytes, 0, NULL, NULL, 0, NULL);
}

static void wgWriteAbsJmp14(BYTE *dst, void *target){
    dst[0] = 0xFF; dst[1] = 0x25;
    dst[2] = 0x00; dst[3] = 0x00; dst[4] = 0x00; dst[5] = 0x00;
    *(uint64_t*)(dst + 6) = (uint64_t)(uintptr_t)target;
}

static BYTE *wgAllocNear(BYTE *target){
    const uintptr_t gran = 0x10000u; // 64KB Windows allocation granularity
    const int64_t maxDist = 0x70000000LL; // Safely within signed +/-2GB rel32
    uintptr_t base = (uintptr_t)target;
    for(int dir = 0; dir < 2; dir++){
        uintptr_t cur = (dir == 0) ? ((base + gran) & ~(gran - 1))
                                   : ((base > gran * 2) ? ((base - gran) & ~(gran - 1)) : 0);
        for(int step = 0; step < 512 && cur > gran; step++){
            int64_t diff = (int64_t)cur - (int64_t)base;
            if(diff > maxDist || diff < -maxDist) break;
            MEMORY_BASIC_INFORMATION mbi;
            if(!VirtualQuery((LPCVOID)cur, &mbi, sizeof mbi)) break;
            if(mbi.State == MEM_FREE && mbi.RegionSize >= 4096){
                uintptr_t cand = ((uintptr_t)mbi.BaseAddress + (gran - 1)) & ~(gran - 1);
                if(cand >= (uintptr_t)mbi.BaseAddress &&
                   cand + 4096 <= (uintptr_t)mbi.BaseAddress + mbi.RegionSize){
                    int64_t cdiff = (int64_t)cand - (int64_t)base;
                    if(cdiff <= maxDist && cdiff >= -maxDist){
                        BYTE *mem = (BYTE*)VirtualAlloc((LPVOID)cand, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                        if(mem) return mem;
                    }
                }
            }
            if(dir == 0){
                uintptr_t next = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
                if(next <= cur) break;
                cur = (next + (gran - 1)) & ~(gran - 1);
            }else{
                if((uintptr_t)mbi.BaseAddress <= gran) break;
                cur = ((uintptr_t)mbi.BaseAddress - gran) & ~(gran - 1);
            }
        }
    }
    return NULL;
}

static int wgInstallHook(BYTE *target, void *detour, void **outOrig, const char *label){
    if(!target || !detour || !outOrig) return 0;
    // Prefer 5-byte E9 near-jump + near trampoline (only needs 5 stolen bytes & supports RIP-relative relocation!)
    BYTE *tramp = wgAllocNear(target);
    int useNear = (tramp != NULL);
    size_t minJmp = useNear ? 5u : 14u;
    int ripOffs[8], ripEnds[8], ripCount = 0;
    size_t stolen = wgDecodePrologueEx(target, minJmp, useNear, ripOffs, ripEnds, 8, &ripCount);
    if(stolen < minJmp){
        if(tramp) VirtualFree(tramp, 0, MEM_RELEASE);
        report(label, (unsigned)stolen);
        report("worldgen hook bytes0", *(const unsigned*)target);
        report("worldgen hook bytes4", *(const unsigned*)(target + 4));
        return 0;
    }
    if(!tramp){
        tramp = (BYTE*)VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if(!tramp) return 0;
    }

    // Layout inside tramp (4096-byte page in near mode, 128 bytes in fallback):
    //   [0..stolen-1]   : stolen prologue bytes (with RIP-relative disp32 relocated if any)
    //   [stolen..+13]   : FF 25 abs jmp back to (target + stolen)
    //   [64..77]        : (near mode) FF 25 abs jmp relay to detour
    memcpy(tramp, target, stolen);
    for(int i = 0; i < ripCount; i++){
        int dOff = ripOffs[i];
        int iEnd = ripEnds[i];
        int32_t oldDisp = 0;
        memcpy(&oldDisp, target + dOff, 4);
        int64_t absTarget = (int64_t)(uintptr_t)(target + iEnd) + (int64_t)oldDisp;
        int64_t newDisp = absTarget - (int64_t)(uintptr_t)(tramp + iEnd);
        if(newDisp < -2147483648LL || newDisp > 2147483647LL){
            VirtualFree(tramp, 0, MEM_RELEASE);
            report(label, 0u);
            return 0;
        }
        int32_t d32 = (int32_t)newDisp;
        memcpy(tramp + dOff, &d32, 4);
    }
    wgWriteAbsJmp14(tramp + stolen, target + stolen);
    BYTE *relay = NULL;
    int32_t rel32 = 0;
    if(useNear){
        relay = tramp + 64;
        wgWriteAbsJmp14(relay, detour);
        int64_t delta = (int64_t)(uintptr_t)relay - (int64_t)(uintptr_t)(target + 5);
        if(delta < -2147483648LL || delta > 2147483647LL){
            VirtualFree(tramp, 0, MEM_RELEASE);
            report(label, 0u);
            return 0;
        }
        rel32 = (int32_t)delta;
    }
    *outOrig = (void*)tramp;

    DWORD oldProt = 0;
    if(!VirtualProtect(target, stolen, PAGE_EXECUTE_READWRITE, &oldProt)){
        VirtualFree(tramp, 0, MEM_RELEASE);
        *outOrig = NULL;
        return 0;
    }
    if(useNear){
        target[0] = 0xE9;
        memcpy(target + 1, &rel32, 4);
        for(size_t i = 5; i < stolen; i++) target[i] = 0x90;
    }else{
        wgWriteAbsJmp14(target, detour);
        for(size_t i = 14; i < stolen; i++) target[i] = 0x90;
    }
    VirtualProtect(target, stolen, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), target, stolen);
    FlushInstructionCache(GetCurrentProcess(), tramp, 80);
    report(label, (unsigned)stolen);
    return 1;
}

typedef int   (*GetRegionBiomeFn)(void *world, int rx, int ry);
typedef float (*GetZoneHeightFn)(void *world, int bx, int by, int flags);
static GetRegionBiomeFn g_origGetRegionBiome = NULL;
static GetZoneHeightFn  g_origGetZoneHeight  = NULL;

static int g_wgVanillaGameSeedCaptured, g_wgVanillaGameSeed;
static int g_wgVanillaClientSeedCaptured, g_wgVanillaClientSeed;
static int g_wgVanillaHostSeedCaptured, g_wgVanillaHostSeed;

static int hookGetRegionBiome(void *world, int rx, int ry){
    // Guard menu/char-creation & out-of-cell queries (e.g. Create New Character querying near 0,0
    // while activeId is a custom cell at 100000,100000). Without this, Ring 50 returns Firelands/Deadlands
    // for the entire Open World and hangs Cube World's spawn-biome finder!
    if(g_wgCellActive){
        if(!wgInActiveCell(rx, ry)) return g_origGetRegionBiome(world, rx, ry);
    }else if(g_wgInMenu){
        return g_origGetRegionBiome(world, rx, ry);
    }
    int sx = rx, sy = ry;
    if(wgCfg.enableWorldGen && !g_wgMpClientBypass && wgCfg.worldSeed > 0){
        int ox = 0, oy = 0;
        wgSeedOffset(wgCfg.worldSeed, &ox, &oy);
        sx += ox; sy += oy;
    }
    int orig = g_origGetRegionBiome(world, sx, sy);
    if(!wgCfg.enableWorldGen || g_wgMpClientBypass) return orig;
    return resolveWorldBiome(orig, rx, ry, (int)g_wgHomeValid, (int)g_wgHomeX, (int)g_wgHomeY);
}

static void applyWorldSeedOnMenu(BYTE *game){
    if(!g_isGameExe || !game || !wgCfg.enableWorldGen || !wgCfg.worldSeed || g_wgMpClientBypass) return;
    __try {
        int *gSeed = (int*)(game + 0x206C);
        if(!g_wgVanillaGameSeedCaptured && *gSeed != 0){
            g_wgVanillaGameSeed = *gSeed;
            g_wgVanillaGameSeedCaptured = 1;
        }
        if(*gSeed != (int)wgCfg.worldSeed){
            *gSeed = (int)wgCfg.worldSeed;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static float hookGetZoneHeight(void *world, int bx, int by, int flags){
    // Steam 1.0 GetZoneHeight is (world, bx, by, flags). Callers pass flags in r9.
    // Dropping flags makes the original read garbage and tears cliffs through new zones.
    float h = g_origGetZoneHeight(world, bx, by, flags);
    if(g_wgInMenu) return h;
    if(g_wgCellActive){
        int rx = (bx >= 0) ? (bx / 4096) : ((bx - 4095) / 4096);
        int ry = (by >= 0) ? (by / 4096) : ((by - 4095) / 4096);
        if(!wgInActiveCell(rx, ry)) return h;
    }
    return scaleTerrainHeight(h);
}

static int wgNeedBiomeHook(const WorldGenConfig *c){
    return (c && c->enableWorldGen && (c->biomeMode != WG_BIOME_VANILLA || c->noOcean != 0u || c->worldSeed > 0u)) ? 1 : 0;
}

static int wgNeedTerrainHook(const WorldGenConfig *c){
    return (c && c->enableWorldGen && sanitizeTerrainScale(c->terrainScalePct) != 100u) ? 1 : 0;
}

static int wgNeedUnrestrictedSpawn(const WorldGenConfig *c){
    return (c && c->enableWorldGen && c->unrestrictedSpawn != 0u) ? 1 : 0;
}

static int wgNeedSeedRandBuf(const WorldGenConfig *c){
    return (c && c->enableWorldGen && c->worldSeed > 0u) ? 1 : 0;
}

// Official CWSDK 7.3 patch (Game::SetRestrictedSpawnRegions at 0x2D1291: 0F 85 <-> 0F 80)
static int applyUnrestrictedSpawnPatch(int unlock){
    if(!g_isGameExe || !g_gameBase || retouch) return 0;
    int ok = 0;
    __try {
        const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER*)g_gameBase;
        if(dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
        const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64*)(g_gameBase + dos->e_lfanew);
        if(nt->Signature != IMAGE_NT_SIGNATURE) return 0;
        if(nt->OptionalHeader.SizeOfImage <= 0x2D1294) return 0;
        BYTE *site = g_gameBase + 0x2D1291;
        if(site[0] == 0x0F && (site[1] == 0x85 || site[1] == 0x80)){
            BYTE want = unlock ? 0x80 : 0x85;
            if(site[1] != want){
                DWORD oldProt = 0;
                if(VirtualProtect(site, 2, PAGE_EXECUTE_READWRITE, &oldProt)){
                    site[1] = want;
                    VirtualProtect(site, 2, oldProt, &oldProt);
                    FlushInstructionCache(GetCurrentProcess(), site, 2);
                }
                report("worldgen unrestricted spawn", unlock ? 1u : 0u);
            }
            ok = (site[1] == want) ? 1 : 0;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){ ok = 0; }
    return ok;
}

static void hookZoneSave(void *world, void *zone);
static void *g_origZoneSave;

static void installWorldGenHooks(void){
    if(!g_isGameExe || !g_gameBase || retouch) return;
    __try {
        const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER*)g_gameBase;
        if(dos->e_magic != IMAGE_DOS_SIGNATURE) return;
        const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64*)(g_gameBase + dos->e_lfanew);
        if(nt->Signature != IMAGE_NT_SIGNATURE) return;
        size_t imgSz = nt->OptionalHeader.SizeOfImage;
        if(!g_biomeHookReady && wgNeedBiomeHook(&wgCfg) && imgSz > 0x2B9080 + 32){
            g_biomeHookReady = wgInstallHook(g_gameBase + 0x2B9080, (void*)hookGetRegionBiome, (void**)&g_origGetRegionBiome, "worldgen biome hook");
        }
        if(!g_terrainHookReady && wgNeedTerrainHook(&wgCfg) && imgSz > 0x35EA0 + 32){
            g_terrainHookReady = wgInstallHook(g_gameBase + 0x35EA0, (void*)hookGetZoneHeight, (void**)&g_origGetZoneHeight, "worldgen terrain hook");
        }
        if(imgSz > 0x2D1294 && (wgNeedUnrestrictedSpawn(&wgCfg) || g_gameBase[0x2D1292] == 0x80)){
            g_spawnUnlockReady = applyUnrestrictedSpawnPatch(wgNeedUnrestrictedSpawn(&wgCfg));
        }
        // Do not hook ZoneSave: stripping spawn points during save mutated live zones
        // and the next load rebuilt terrain from incomplete zone data.
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static int queryCurrentBiome(BYTE *world, int rx, int ry){
    if(!g_isGameExe || !g_gameBase || !world) return -1;
    int b = -1;
    __try {
        GetRegionBiomeFn fn = (GetRegionBiomeFn)(g_gameBase + 0x2B9080);
        b = fn(world, rx, ry);
    }__except(EXCEPTION_EXECUTE_HANDLER){ b = -1; }
    return (b >= 0 && b < 14) ? b : -1;
}

// Queries World::GetZoneStructureHeight (0x35EA0), which takes BLOCK coordinates (see CWSDK Zone.cpp:108)
static float queryZoneHeight(BYTE *world, int bx, int by){
    if(!g_isGameExe || !g_gameBase || !world) return 64.0f;
    float h = 64.0f;
    __try {
        GetZoneHeightFn fn = g_origGetZoneHeight ? g_origGetZoneHeight : (GetZoneHeightFn)(g_gameBase + 0x35EA0);
        h = fn(world, bx, by, 0);
        h = scaleTerrainHeight(h);
    }__except(EXCEPTION_EXECUTE_HANDLER){ h = 64.0f; }
    if(!(h == h) || h < 32.0f) h = 32.0f;
    if(h > 260.0f) h = 260.0f;
    return h;
}

// ============================================================
// v3.6 Live Seed Terrain Noise (163 .rdata doubles) + 77 World::seeded_rand_buf ints
// ============================================================
static const struct { uint32_t rva; uint64_t vanillaBits; } kWgNoiseTable[163] = {
    { 0x42E900u, 0x4063600000000000ULL }, { 0x42E910u, 0x408F580000000000ULL },
    { 0x42E918u, 0x40A0A60000000000ULL }, { 0x42E920u, 0x40AAA60000000000ULL },
    { 0x42E928u, 0x40C1128000000000ULL }, { 0x42E930u, 0x40E01C0000000000ULL },
    { 0x42EED8u, 0x4072B00000000000ULL }, { 0x42EEE0u, 0x4081B80000000000ULL },
    { 0x42EEE8u, 0x40931C0000000000ULL }, { 0x42EEF0u, 0x40C0780000000000ULL },
    { 0x42EEF8u, 0x40C26C0000000000ULL }, { 0x42EF00u, 0x40C26F0000000000ULL },
    { 0x42EF08u, 0x40D266C000000000ULL }, { 0x42EF10u, 0x40F621A000000000ULL },
    { 0x432D80u, 0x408A580000000000ULL }, { 0x438220u, 0x407B000000000000ULL },
    { 0x438228u, 0x408DF00000000000ULL }, { 0x438230u, 0x408EB80000000000ULL },
    { 0x438238u, 0x40A2420000000000ULL }, { 0x438240u, 0x40B1160000000000ULL },
    { 0x438248u, 0x40B12A0000000000ULL }, { 0x438250u, 0x40BDCF0000000000ULL },
    { 0x438258u, 0x40C1140000000000ULL }, { 0x438260u, 0x40C1870000000000ULL },
    { 0x438268u, 0x40C3398000000000ULL }, { 0x438270u, 0x40C3550000000000ULL },
    { 0x446150u, 0x4081080000000000ULL }, { 0x446158u, 0x4090280000000000ULL },
    { 0x446160u, 0x40A0AA0000000000ULL }, { 0x446168u, 0x40A2F00000000000ULL },
    { 0x446170u, 0x40A9580000000000ULL }, { 0x446178u, 0x40AAD00000000000ULL },
    { 0x446180u, 0x40BDF10000000000ULL }, { 0x446188u, 0x40C0600000000000ULL },
    { 0x446190u, 0x40C38D0000000000ULL }, { 0x4461A0u, 0x40E0B74000000000ULL },
    { 0x4461A8u, 0x40EFF72000000000ULL }, { 0x4461B0u, 0x40F5BAB000000000ULL },
    { 0x472218u, 0x4041800000000000ULL }, { 0x472228u, 0x4075700000000000ULL },
    { 0x472230u, 0x407AF00000000000ULL }, { 0x472238u, 0x407BC00000000000ULL },
    { 0x472240u, 0x4081A80000000000ULL }, { 0x472248u, 0x4088500000000000ULL },
    { 0x472250u, 0x408B480000000000ULL }, { 0x472258u, 0x408C400000000000ULL },
    { 0x472260u, 0x408F480000000000ULL }, { 0x472268u, 0x409CB80000000000ULL },
    { 0x472270u, 0x409D6C0000000000ULL }, { 0x472278u, 0x40A2540000000000ULL },
    { 0x472280u, 0x40A95A0000000000ULL }, { 0x472288u, 0x40A9700000000000ULL },
    { 0x472290u, 0x40AA460000000000ULL }, { 0x472298u, 0x40B08A0000000000ULL },
    { 0x4722A0u, 0x40B0F70000000000ULL }, { 0x4722A8u, 0x40B4850000000000ULL },
    { 0x4722B0u, 0x40B6200000000000ULL }, { 0x4722B8u, 0x40B7700000000000ULL },
    { 0x4722C0u, 0x40B9930000000000ULL }, { 0x4722C8u, 0x40B9A60000000000ULL },
    { 0x4722D0u, 0x40B9B10000000000ULL }, { 0x4722D8u, 0x40B9FE0000000000ULL },
    { 0x4722E0u, 0x40BA080000000000ULL }, { 0x4722E8u, 0x40BA0B0000000000ULL },
    { 0x4722F0u, 0x40BA160000000000ULL }, { 0x4722F8u, 0x40BA790000000000ULL },
    { 0x472300u, 0x40BB5F0000000000ULL }, { 0x472308u, 0x40BD320000000000ULL },
    { 0x472310u, 0x40BDEA0000000000ULL }, { 0x472318u, 0x40BDFD0000000000ULL },
    { 0x472320u, 0x40BE3F0000000000ULL }, { 0x472328u, 0x40BEC20000000000ULL },
    { 0x472330u, 0x40C08C8000000000ULL }, { 0x472338u, 0x40C1138000000000ULL },
    { 0x472340u, 0x40C11A8000000000ULL }, { 0x472348u, 0x40C1228000000000ULL },
    { 0x472350u, 0x40C1568000000000ULL }, { 0x472358u, 0x40C15B8000000000ULL },
    { 0x472360u, 0x40C1728000000000ULL }, { 0x472368u, 0x40C1888000000000ULL },
    { 0x472370u, 0x40C18E8000000000ULL }, { 0x472378u, 0x40C1930000000000ULL },
    { 0x472380u, 0x40C1BA0000000000ULL }, { 0x472388u, 0x40C1BF8000000000ULL },
    { 0x472390u, 0x40C2088000000000ULL }, { 0x472398u, 0x40C26D0000000000ULL },
    { 0x4723A0u, 0x40C3500000000000ULL }, { 0x4723A8u, 0x40C55F8000000000ULL },
    { 0x4723B0u, 0x40C5740000000000ULL }, { 0x4723B8u, 0x40C7E48000000000ULL },
    { 0x4723C8u, 0x40D694C000000000ULL }, { 0x4723D0u, 0x40D6E20000000000ULL },
    { 0x4723D8u, 0x40E038E000000000ULL }, { 0x4723E0u, 0x40E0454000000000ULL },
    { 0x4723E8u, 0x40E4B80000000000ULL }, { 0x4723F0u, 0x40E51C4000000000ULL },
    { 0x4723F8u, 0x40E51EE000000000ULL }, { 0x472400u, 0x40EA19E000000000ULL },
    { 0x472408u, 0x40EA8A8000000000ULL }, { 0x472410u, 0x40EB1EE000000000ULL },
    { 0x472418u, 0x40EB1F2000000000ULL }, { 0x472420u, 0x40ED864000000000ULL },
    { 0x472428u, 0x40EF86A000000000ULL }, { 0x472430u, 0x40F240D000000000ULL },
    { 0x472438u, 0x40F2B63000000000ULL }, { 0x472440u, 0x40F3036000000000ULL },
    { 0x472448u, 0x40F38D4000000000ULL }, { 0x472450u, 0x40F496D000000000ULL },
    { 0x472458u, 0x40F4995000000000ULL }, { 0x472460u, 0x40F5746000000000ULL },
    { 0x472468u, 0x40F58A9000000000ULL }, { 0x472470u, 0x40F5B9D000000000ULL },
    { 0x472478u, 0x40F7F3F000000000ULL }, { 0x472480u, 0x40F8081000000000ULL },
    { 0x472488u, 0x40F8212000000000ULL }, { 0x472490u, 0x40F8243000000000ULL },
    { 0x472498u, 0x40F82A8000000000ULL }, { 0x4724A0u, 0x40F85E0000000000ULL },
    { 0x4724B8u, 0x40FE0F3000000000ULL }, { 0x4724C0u, 0x40FE1B9000000000ULL },
    { 0x4724C8u, 0x410842B800000000ULL }, { 0x4724D0u, 0x410C97D000000000ULL },
    { 0x4724D8u, 0x410E33A000000000ULL }, { 0x4724E0u, 0x4113BBE800000000ULL },
    { 0x4724E8u, 0x4114244C00000000ULL }, { 0x4724F0u, 0x41210BF600000000ULL },
    { 0x4724F8u, 0x4123C3BC00000000ULL }, { 0x472500u, 0x4123FA9200000000ULL },
    { 0x472508u, 0x4128B6D400000000ULL }, { 0x472510u, 0x412AFF4C00000000ULL },
    { 0x472518u, 0x4141DEE400000000ULL }, { 0x472520u, 0x415026FE80000000ULL },
    { 0x472528u, 0x4150F76A40000000ULL }, { 0x472530u, 0x4154641040000000ULL },
    { 0x472538u, 0x4154BB2C40000000ULL }, { 0x472540u, 0x41552F4940000000ULL },
    { 0x472548u, 0x4158A02540000000ULL }, { 0x472550u, 0x415CDE33C0000000ULL },
    { 0x472558u, 0x415F01D040000000ULL }, { 0x472560u, 0x41600AFE40000000ULL },
    { 0x472568u, 0x4197791F68000000ULL }, { 0x473368u, 0x40F5EEA000000000ULL },
    { 0x473960u, 0x4075100000000000ULL }, { 0x473968u, 0x4085280000000000ULL },
    { 0x473970u, 0x4087380000000000ULL }, { 0x473978u, 0x4087F00000000000ULL },
    { 0x473980u, 0x40AB380000000000ULL }, { 0x473988u, 0x40AE080000000000ULL },
    { 0x473990u, 0x40B5BD0000000000ULL }, { 0x473998u, 0x40C0790000000000ULL },
    { 0x4739A0u, 0x40C07A8000000000ULL }, { 0x4739A8u, 0x40C0B48000000000ULL },
    { 0x4739B0u, 0x40C26B8000000000ULL }, { 0x4739B8u, 0x40C2718000000000ULL },
    { 0x4739C0u, 0x40F11BB000000000ULL }, { 0x4739D0u, 0x40F8474000000000ULL },
    { 0x4739D8u, 0x40F8668000000000ULL }, { 0x4739E0u, 0x40FE16C000000000ULL },
    { 0x4739E8u, 0x4100051000000000ULL }, { 0x4739F8u, 0x4128AB3800000000ULL },
    { 0x473A00u, 0x412B2CB400000000ULL }, { 0x473A08u, 0x412B4EF800000000ULL },
    { 0x473A10u, 0x4141CB2480000000ULL }
};

static const struct { uint32_t offset; uint32_t count; } kWgRandBufDesc[16] = {
    { 0x244u,  1u }, { 0x224u,  4u }, { 0x248u, 20u }, { 0x298u,  2u },
    { 0x2A0u,  2u }, { 0x2A8u,  2u }, { 0x2B0u,  2u }, { 0x2B8u,  8u },
    { 0x2D8u,  6u }, { 0x2F0u,  6u }, { 0x308u, 10u }, { 0x330u,  4u },
    { 0x340u,  2u }, { 0x234u,  4u }, { 0x348u,  2u }, { 0x350u,  2u }
};

static BYTE g_wgNoiseVerified[163];
static int g_wgNoiseInited, g_wgNoiseVerifiedCount;
static int g_wgRandVanillaCaptured, g_wgRandMutated, g_wgSeedMutated, g_wgRandVanilla[77];
static unsigned g_appliedTerrainSeed = 0xFFFFFFFFu;
static unsigned g_noisePatchCount = 0;

static void wgResetRandBufVanillaForTest(void){
    g_wgRandVanillaCaptured = 0;
    g_wgRandMutated = 0;
    g_wgSeedMutated = 0;
    g_wgVanillaGameSeedCaptured = 0;
    g_wgVanillaClientSeedCaptured = 0;
    g_wgVanillaHostSeedCaptured = 0;
    memset(g_wgRandVanilla, 0, sizeof g_wgRandVanilla);
    g_appliedTerrainSeed = 0xFFFFFFFFu;
}

static uint64_t wgDeriveNoiseDouble(uint64_t vanillaBits, unsigned seed, unsigned idx){
    if(seed == 0) return vanillaBits;
    double v = 0.0;
    memcpy(&v, &vanillaBits, sizeof v);
    if(!(v == v) || v <= 0.0 || v > 1e15) return vanillaBits;
    unsigned h = wgHash2D((int)seed, (int)idx, 0x4E4F4953u);
    double factor = 0.65 + ((double)(h % 7001u) / 10000.0); // [0.65 .. 1.35]
    double nv = (double)(int64_t)(v * factor + 0.5);
    if(!(nv == nv) || nv < 1.0) nv = 1.0;
    uint64_t outBits = 0;
    memcpy(&outBits, &nv, sizeof outBits);
    return outBits;
}

static int wgDeriveRandBufInt(int vanillaVal, unsigned seed, unsigned idx){
    if(seed == 0 || vanillaVal == 0) return vanillaVal;
    int neg = (vanillaVal < 0);
    unsigned mag = neg ? (unsigned)(-(int64_t)vanillaVal) : (unsigned)vanillaVal;
    unsigned lo = (mag > 1u) ? (mag / 2u) : 1u;
    unsigned span = mag + 1u; // [0.5*mag .. 1.5*mag]
    unsigned h = wgHash2D((int)seed, (int)idx, 0x52414E44u);
    unsigned nm = lo + (h % span);
    if(nm == 0u) nm = 1u;
    if(nm > 0x7FFFFFFEu) nm = 0x7FFFFFFEu;
    return neg ? -(int)nm : (int)nm;
}

static void wgInitNoisePatch(void){
    if(g_wgNoiseInited) return;
    g_wgNoiseInited = 1;
    g_wgNoiseVerifiedCount = 0;
    if(!g_isGameExe || !g_gameBase || retouch) return;
    __try {
        const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER*)g_gameBase;
        if(dos->e_magic != IMAGE_DOS_SIGNATURE) return;
        const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64*)(g_gameBase + dos->e_lfanew);
        if(nt->Signature != IMAGE_NT_SIGNATURE) return;
        if(nt->OptionalHeader.SizeOfImage <= 0x473A18u) return;
        for(unsigned i = 0; i < 163u; i++){
            uint64_t cur = *(const uint64_t*)(g_gameBase + kWgNoiseTable[i].rva);
            if(cur == kWgNoiseTable[i].vanillaBits){
                g_wgNoiseVerified[i] = 1;
                g_wgNoiseVerifiedCount++;
            }
        }
        if(g_wgNoiseVerifiedCount < 160){
            memset(g_wgNoiseVerified, 0, sizeof g_wgNoiseVerified);
            g_wgNoiseVerifiedCount = 0;
        }
        report("worldgen noise constants verified", (unsigned)g_wgNoiseVerifiedCount);
    }__except(EXCEPTION_EXECUTE_HANDLER){
        memset(g_wgNoiseVerified, 0, sizeof g_wgNoiseVerified);
        g_wgNoiseVerifiedCount = 0;
    }
}

static void wgApplyRandBufsToWorld(BYTE *world, unsigned seed){
    if(!world) return;
    if(seed == 0u && (!g_wgRandVanillaCaptured || !g_wgRandMutated)) return;
    __try {
        if(!g_wgRandVanillaCaptured){
            int tmp[77] = {0};
            int anyNonZero = 0;
            unsigned flat = 0;
            for(unsigned b = 0; b < 16u; b++){
                const int *src = (const int*)(world + kWgRandBufDesc[b].offset);
                for(unsigned k = 0; k < kWgRandBufDesc[b].count && flat < 77u; k++, flat++){
                    tmp[flat] = src[k];
                    if(src[k] != 0) anyNonZero = 1;
                }
            }
            if(!anyNonZero) return; // Never latch an uninitialized all-zero world struct!
            memcpy(g_wgRandVanilla, tmp, sizeof g_wgRandVanilla);
            g_wgRandVanillaCaptured = 1;
        }
        unsigned flat = 0;
        for(unsigned b = 0; b < 16u; b++){
            int *dst = (int*)(world + kWgRandBufDesc[b].offset);
            for(unsigned k = 0; k < kWgRandBufDesc[b].count && flat < 77u; k++, flat++){
                dst[k] = wgDeriveRandBufInt(g_wgRandVanilla[flat], seed, flat);
            }
        }
        if(seed > 0u) g_wgRandMutated = 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static unsigned wgRestoreVanillaNoisePages(BYTE *base, const BYTE verified[163], unsigned *outPageCalls){
    unsigned patched = 0, pageCalls = 0;
    if(outPageCalls) *outPageCalls = 0;
    if(!base || !verified) return 0;
    __try {
        for(unsigned i = 0; i < 163u; i++){
            if(!verified[i]) continue;
            uint64_t *slot = (uint64_t*)(base + kWgNoiseTable[i].rva);
            uint64_t want = kWgNoiseTable[i].vanillaBits;
            if(*slot == want){
                patched++;
                continue;
            }
            uintptr_t pageAddr = ((uintptr_t)slot) & ~(uintptr_t)0xFFFu;
            size_t protSize = (((uintptr_t)slot + sizeof(uint64_t)) > (pageAddr + 4096u)) ? 8192u : 4096u;
            DWORD oldProt = 0;
            if(VirtualProtect((LPVOID)pageAddr, protSize, PAGE_READWRITE, &oldProt)){
                pageCalls++;
                *slot = want;
                patched++;
                while(i + 1u < 163u){
                    if(!verified[i + 1u]){ i++; continue; }
                    uintptr_t nextAddr = (uintptr_t)(base + kWgNoiseTable[i + 1u].rva);
                    if(nextAddr < pageAddr || nextAddr + sizeof(uint64_t) > pageAddr + protSize) break;
                    i++;
                    uint64_t *nextSlot = (uint64_t*)nextAddr;
                    uint64_t nextWant = kWgNoiseTable[i].vanillaBits;
                    if(*nextSlot != nextWant) *nextSlot = nextWant;
                    patched++;
                }
                VirtualProtect((LPVOID)pageAddr, protSize, oldProt, &oldProt);
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(outPageCalls) *outPageCalls = pageCalls;
    return patched;
}

static int wgApplySeedTerrain(BYTE *game, unsigned seed){
    if(retouch) return 0;
    installWorldGenHooks();
    unsigned patched = 0;
    if(g_isGameExe && g_gameBase){
        wgInitNoisePatch();
        if(g_wgNoiseVerifiedCount >= 160){
            // Always keep the 163 .rdata noise constants at exact VANILLA values!
            // Grouped by 4KB page so VirtualProtect is 0 calls when clean and <=6 calls if dirty.
            patched = wgRestoreVanillaNoisePages(g_gameBase, g_wgNoiseVerified, NULL);
        }
    }
    if(game && (seed > 0u || g_wgSeedMutated || g_wgRandMutated)){
        __try {
            int *gSeed = (int*)(game + 0x206C);
            if(!g_wgVanillaGameSeedCaptured && *gSeed != 0){ g_wgVanillaGameSeed = *gSeed; g_wgVanillaGameSeedCaptured = 1; }
            if(seed > 0u) *gSeed = (int)seed;
            else if(g_wgVanillaGameSeedCaptured) *gSeed = g_wgVanillaGameSeed;

            BYTE *clientWorld = *(BYTE**)(game + 0x08);
            if(clientWorld){
                int *cwSeed = (int*)(clientWorld + 0x220);
                if(!g_wgVanillaClientSeedCaptured && *cwSeed != 0){ g_wgVanillaClientSeed = *cwSeed; g_wgVanillaClientSeedCaptured = 1; }
                if(seed > 0u) *cwSeed = (int)seed;
                else if(g_wgVanillaClientSeedCaptured) *cwSeed = g_wgVanillaClientSeed;
                wgApplyRandBufsToWorld(clientWorld, seed);
            }
            if(g_isGameExe){
                BYTE *hostWorld = game + 0x6F0;
                int *hwSeed = (int*)(hostWorld + 0x220);
                if(!g_wgVanillaHostSeedCaptured && *hwSeed != 0){ g_wgVanillaHostSeed = *hwSeed; g_wgVanillaHostSeedCaptured = 1; }
                if(seed > 0u) *hwSeed = (int)seed;
                else if(g_wgVanillaHostSeedCaptured) *hwSeed = g_wgVanillaHostSeed;
                wgApplyRandBufsToWorld(hostWorld, seed);
            }
            if(seed > 0u){
                g_wgSeedMutated = 1;
            }else{
                g_wgSeedMutated = 0;
                g_wgRandMutated = 0;
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    g_appliedTerrainSeed = seed;
    g_noisePatchCount = patched;
    return (int)patched;
}

// ============================================================
// OnZoneGenerated (CWSDK 7.3 vt[5]): Extra Hostile Mob Spawns
// Ring density works even when WorldGen is off. Boosted zones are
// remembered in LevelPoints.ini so world.db is never rewritten here.
// ============================================================
enum { SPAWN_BOOST_MAX = 512, SPAWN_BOOST_MARK = 0x54525047, SPAWN_BOOST_PTRS = 2048 };

static char g_spawnBoostWorld[64] = "world_default";
static int g_spawnBoostZx[SPAWN_BOOST_MAX], g_spawnBoostZy[SPAWN_BOOST_MAX];
static unsigned g_spawnBoostCount;
static int g_spawnBoostLoaded;
static SRWLOCK g_spawnBoostLock = SRWLOCK_INIT;
static BYTE *g_boostSpawnPtrs[SPAWN_BOOST_PTRS];
static unsigned g_boostSpawnPtrCount;

static unsigned ringExtraMobSpawns(unsigned ring){
    if(ring == 0) return 0;
    if(ring >= 4) return 4;
    return ring;
}

static unsigned extraMobTarget(unsigned ring){
    unsigned extra = ringExtraMobSpawns(ring);
    if(wgCfg.enableWorldGen){
        unsigned wg = min(wgCfg.extraMobSpawns, 4u);
        if(wg > extra) extra = wg;
    }
    return extra;
}

// Organic Poisson-style zone filter: prevents checkerboard/grid spawns across 64x64 zones.
// Returns 1 only when (zx,zy) is a strict local peak in its 3x3 neighborhood AND passes ring chance.
static int wgZoneAllowsOrganicPack(int zx, int zy, unsigned seed, unsigned ring, unsigned extra){
    if(extra == 0u) return 0;
    unsigned salt = 0x5041434Bu ^ (seed * 2654435761u);
    unsigned center = wgHash2D(zx, zy, salt);
    // Strict 3x3 local maximum guarantees no two extra packs ever sit in adjacent 64x64 cells
    for(int dy = -1; dy <= 1; dy++){
        for(int dx = -1; dx <= 1; dx++){
            if(!dx && !dy) continue;
            unsigned nb = wgHash2D(zx + dx, zy + dy, salt);
            if(nb > center || (nb == center && (dx < 0 || (dx == 0 && dy < 0)))) return 0;
        }
    }
    // Natural peak density is ~11.1%; throttle slightly in low rings so world feels organic & calm
    unsigned keepPct = (ring <= 1u) ? 65u : (ring == 2u) ? 80u : 100u;
    unsigned roll = wgHash2D(zx, zy, salt ^ 0x9E3779B9u) % 100u;
    return roll < keepPct ? 1 : 0;
}

// Check if zone already contains friendly town/village NPCs (hostility_type 3=NPC, 4=NPCInteract)
static int zoneHasFriendlyNpc(BYTE *zone){
    if(!zone) return 0;
    __try {
        BYTE *head = *(BYTE**)(zone + 0x460);
        if(!head) return 0;
        BYTE *stack[64];
        int spn = 0, guard = 0;
        BYTE *node = *(BYTE**)(head + 0x08);
        while(node && node != head && guard++ < 4096){
            if(*(BYTE*)(node + 0x19)) break;
            BYTE *spawn = *(BYTE**)(node + 0x28);
            if(spawn){
                int kind = *(int*)(spawn + 0x1C);
                if(kind == 3 || kind == 4) return 1;
            }
            BYTE *right = *(BYTE**)(node + 0x10);
            if(right && right != head && !*(BYTE*)(right + 0x19) && spn < 64) stack[spn++] = right;
            node = *(BYTE**)node;
            if((!node || node == head || *(BYTE*)(node + 0x19)) && spn) node = stack[--spn];
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return 0;
}

static void spawnBoostIniKey(wchar_t *out, size_t cap){
    wchar_t wid[64];
    MultiByteToWideChar(CP_UTF8, 0, g_spawnBoostWorld[0] ? g_spawnBoostWorld : "world_default", -1, wid, 64);
    swprintf(out, cap, L"boost_%ls", wid);
}

static int hasSpawnBoostZone(int zx, int zy){
    for(unsigned i = 0; i < g_spawnBoostCount; i++)
        if(g_spawnBoostZx[i] == zx && g_spawnBoostZy[i] == zy) return 1;
    return 0;
}

static void spawnBoostSidecarPath(wchar_t *out, size_t cap){
    wchar_t dir[MAX_PATH];
    wcsncpy(dir, file, MAX_PATH - 1);
    dir[MAX_PATH - 1] = 0;
    wchar_t *slash = wcsrchr(dir, L'\\');
    if(slash) *slash = 0;
    wchar_t wid[64];
    MultiByteToWideChar(CP_UTF8, 0, g_spawnBoostWorld[0] ? g_spawnBoostWorld : "world_default", -1, wid, 64);
    swprintf(out, cap, L"%ls\\ThaiRPG_SpawnBoost_%ls.txt", dir, wid);
}

static void parseSpawnBoostList(const wchar_t *p){
    while(p && *p && g_spawnBoostCount < SPAWN_BOOST_MAX){
        int zx = 0, zy = 0;
        if(swscanf(p, L"%d,%d", &zx, &zy) < 2) break;
        g_spawnBoostZx[g_spawnBoostCount] = zx;
        g_spawnBoostZy[g_spawnBoostCount] = zy;
        g_spawnBoostCount++;
        while(*p && *p != L';' && *p != L'\n' && *p != L'\r') p++;
        if(*p == L';' || *p == L'\n' || *p == L'\r') p++;
        while(*p == L';' || *p == L'\n' || *p == L'\r') p++;
    }
}

static void loadSpawnBoost(void){
    g_spawnBoostCount = 0;
    g_spawnBoostLoaded = 1;
    if(!file[0]) return;
    wchar_t path[MAX_PATH];
    spawnBoostSidecarPath(path, MAX_PATH);
    FILE *fp = _wfopen(path, L"rb");
    if(fp){
        char raw[32768] = {0};
        size_t n = fread(raw, 1, 32767, fp);
        fclose(fp);
        raw[n] = 0;
        wchar_t wide[32768];
        MultiByteToWideChar(CP_UTF8, 0, raw, -1, wide, 32768);
        parseSpawnBoostList(wide);
        return;
    }
    wchar_t key[80], buf[8192] = {0};
    spawnBoostIniKey(key, 80);
    GetPrivateProfileStringW(L"SpawnBoost", key, L"", buf, 8192, file);
    parseSpawnBoostList(buf);
}

static void saveSpawnBoost(void){
    if(!file[0]) return;
    wchar_t path[MAX_PATH];
    spawnBoostSidecarPath(path, MAX_PATH);
    FILE *fp = _wfopen(path, L"wb");
    if(!fp) return;
    for(unsigned i = 0; i < g_spawnBoostCount; i++){
        fprintf(fp, "%d,%d;", g_spawnBoostZx[i], g_spawnBoostZy[i]);
    }
    fclose(fp);
}

static void setSpawnBoostWorld(const char *id){
    const char *wid = (id && id[0]) ? id : "world_default";
    AcquireSRWLockExclusive(&g_spawnBoostLock);
    if(g_spawnBoostLoaded && strcmp(g_spawnBoostWorld, wid) == 0){
        ReleaseSRWLockExclusive(&g_spawnBoostLock);
        return;
    }
    strncpy(g_spawnBoostWorld, wid, 63);
    g_spawnBoostWorld[63] = 0;
    loadSpawnBoost();
    ReleaseSRWLockExclusive(&g_spawnBoostLock);
}

static void rememberSpawnBoostZone(int zx, int zy){
    if(!g_spawnBoostLoaded) loadSpawnBoost();
    if(hasSpawnBoostZone(zx, zy)) return;
    if(g_spawnBoostCount >= SPAWN_BOOST_MAX) return;
    g_spawnBoostZx[g_spawnBoostCount] = zx;
    g_spawnBoostZy[g_spawnBoostCount] = zy;
    g_spawnBoostCount++;
    saveSpawnBoost();
}

static int spawnIsBoosted(const BYTE *spawn){
    if(!spawn) return 0;
    if(*(const int*)(spawn + 0x30) == SPAWN_BOOST_MARK) return 1;
    for(unsigned i = 0; i < g_boostSpawnPtrCount; i++)
        if(g_boostSpawnPtrs[i] == spawn) return 1;
    return 0;
}

static void rememberBoostSpawnPtr(BYTE *spawn){
    if(!spawn) return;
    for(unsigned i = 0; i < g_boostSpawnPtrCount; i++)
        if(g_boostSpawnPtrs[i] == spawn) return;
    if(g_boostSpawnPtrCount < SPAWN_BOOST_PTRS)
        g_boostSpawnPtrs[g_boostSpawnPtrCount++] = spawn;
}

static void forgetBoostSpawnPtr(BYTE *spawn){
    for(unsigned i = 0; i < g_boostSpawnPtrCount; i++){
        if(g_boostSpawnPtrs[i] == spawn){
            g_boostSpawnPtrs[i] = g_boostSpawnPtrs[--g_boostSpawnPtrCount];
            return;
        }
    }
}

#include "lp/WildBreeds.h"
static unsigned countMarkedZoneSpawns(BYTE *zone,int *hasPair){
    unsigned marked = 0;
    if(!zone) return 0;
    __try {
        BYTE *head = *(BYTE**)(zone + 0x460);
        if(!head) return 0;
        BYTE *stack[64];
        int spn = 0;
        BYTE *node = *(BYTE**)(head + 0x08);
        int guard = 0;
        while(node && node != head && guard++ < 4096){
            if(*(BYTE*)(node + 0x19)) break;
            BYTE *spawn = *(BYTE**)(node + 0x28);
            if(spawn && *(int*)(spawn+0x30)==WILD_PAIR_MARK)*hasPair=1;
            else if(spawnIsBoosted(spawn)) marked++;
            BYTE *right = *(BYTE**)(node + 0x10);
            if(right && right != head && !*(BYTE*)(right + 0x19) && spn < 64) stack[spn++] = right;
            node = *(BYTE**)node;
            if((!node || node == head || *(BYTE*)(node + 0x19)) && spn) node = stack[--spn];
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return marked;
    }
    return marked;
}

static int pickBiomeHostileRace(int biome, unsigned h){
    if(biome == BIOME_WETLANDS || biome == BIOME_OCEAN){
        static const int p[3] = {12, 6, 4}; // Frogman, Lizardman, Goblin
        return p[h % 3] + (int)((h >> 4) & 1);
    }
    if(biome == BIOME_DESERT){
        static const int p[3] = {6, 10, 14}; // Lizardman, Orc, Undead
        return p[h % 3] + (int)((h >> 4) & 1);
    }
    if(biome == BIOME_SNOWFOREST || biome == BIOME_SNOWLANDS || biome == BIOME_MOUNTAINS){
        static const int p[3] = {8, 10, 14}; // Dwarf, Orc, Undead
        return p[h % 3] + (int)((h >> 4) & 1);
    }
    if(biome == BIOME_DARKWOODS || biome == BIOME_DEADLANDS || biome == BIOME_FIRELANDS){
        static const int p[3] = {14, 10, 0}; // Undead, Orc, Dark Elf
        return p[h % 3] + (int)((h >> 4) & 1);
    }
    static const int p[4] = {4, 10, 0, 2}; // Goblin, Orc, Elf, Human bandits
    return p[h % 4] + (int)((h >> 4) & 1);
}

static int calcSpawnMobLevel(unsigned ring, unsigned h){
    unsigned lo = 1u, span = 2u;
    if(ring == 0u){ lo = 1u; span = 2u; }       // 1..2 stars
    else if(ring == 1u){ lo = 1u; span = 3u; }  // 1..3 stars
    else if(ring == 2u){ lo = 2u; span = 3u; }  // 2..4 stars
    else if(ring == 3u){ lo = 3u; span = 2u; }  // 3..4 stars
    else { lo = 3u; span = 3u; }                // 3..5 stars (never > 5!)
    unsigned lv = lo + (h % span);
    if(lv < 1u) lv = 1u;
    if(lv > 5u) lv = 5u;
    return (int)lv;
}

typedef struct { int64_t x, y, z; } LongVec3;
typedef struct { int x, y; } IntVec2;

#include "lp/WildPair.h"
static void onZoneGenerated(Mod *m, BYTE *zone){
    (void)m;
    if(!active || retouch || g_wgMpClientBypass || !g_isGameExe || !g_gameBase || !zone) return;

    if(wsCheckZone && InterlockedExchange(&wsCheckZone,0))report("world travel zone generated",1);
    __try {
        BYTE *world = *(BYTE**)(zone + 0x08);
        if(!world) return;
        int zx = *(int*)(zone + 0x10);
        int zy = *(int*)(zone + 0x14);
        int rx = (zx >= 0) ? (zx / 64) : ((zx - 63) / 64);
        int ry = (zy >= 0) ? (zy / 64) : ((zy - 63) / 64);
        if(g_wgCellActive && !wgInActiveCell(rx, ry)) return;
        unsigned ring = g_wgHomeValid ? calcZoneRing(rx, ry, (int)g_wgHomeX, (int)g_wgHomeY) : 0u;
        unsigned worldSeed = (unsigned)*(int*)(world + 0x220);
        unsigned rawExtra = extraMobTarget(ring);
        unsigned extra = wgZoneAllowsOrganicPack(zx, zy, worldSeed ^ wgCfg.worldSeed, ring, rawExtra) ? rawExtra : 0u;
        unsigned wildHash=wgHash2D(zx,zy,0x75ab94ceu ^ worldSeed);
        int breed=wildEnabled?wildPick(wildHash):-1;
        if(!extra && breed<0)return;
        int hasPair=0;
        AcquireSRWLockExclusive(&g_spawnBoostLock);
        if(!g_spawnBoostLoaded) loadSpawnBoost();
        unsigned present=countMarkedZoneSpawns(zone,&hasPair);
        ReleaseSRWLockExclusive(&g_spawnBoostLock);
        if(hasPair)breed=-1;
        if((extra || breed>=0) && zoneHasFriendlyNpc(zone)){ extra = 0u; if(breed>=0 && !wildTameable(breed)) breed = -1; }
        if(present>=extra && breed<0)return;
        int biome = queryCurrentBiome(world, rx, ry);
        if(biome == BIOME_OCEAN) return;

        typedef void*     (*GameNewFn)(size_t);
        typedef void*     (*SpCtorFn)(void*);
        typedef LongVec3* (*ZoneWorldPosFn)(void*, LongVec3*, int, int);
        typedef void      (*GenAppFn)(int*, void*, void*, char);
        typedef void      (*GenDataFn)(int, int, int, int, int, char*, char*, void*, void*, int*, void*, void*);
        typedef void      (*AddSpFn)(void*, void*);

        GameNewFn      gameNew  = (GameNewFn)(g_gameBase + 0x392BAC);
        SpCtorFn       spCtor   = (SpCtorFn)(g_gameBase + 0x118A60);
        ZoneWorldPosFn getPos   = (ZoneWorldPosFn)(g_gameBase + 0x31C0E0);
        GenAppFn       genApp   = (GenAppFn)(g_gameBase + 0x53E80);
        GenDataFn      genData  = (GenDataFn)(g_gameBase + 0x511E0);
        AddSpFn        addSp    = (AddSpFn)(g_gameBase + 0x119530);

        unsigned added = 0;
        if(breed>=0 && biome>=0){
            WildFactory factory={gameNew,spCtor,getPos,genApp,genData,addSp};
            if(wildPair(&factory,zone,wildHash,breed,ring)==2){
                static LONG made[WILD_COUNT];
                if(InterlockedIncrement(&made[breed])<=3)report("wild pair created id",breed);
            }
        }
        // Spawn as a cohesive organic pack around one flat dry clearing (never scattered grid pawns)
        if(present < extra){
            unsigned campH = wgHash2D(zx, zy, 0xC4A7B100u ^ (worldSeed * 1664525u));
            int anchorX = 14 + (int)(campH % 36u);
            int anchorY = 14 + (int)((campH >> 8) % 36u);
            LongVec3 anchorPos = {0, 0, 0}, chkX = {0, 0, 0}, chkY = {0, 0, 0};
            getPos(zone, &anchorPos, anchorX, anchorY);
            getPos(zone, &chkX, anchorX + 4, anchorY);
            getPos(zone, &chkY, anchorX, anchorY + 4);
            int flatEnough = (anchorPos.z > 2LL * 65536LL) &&
                             (llabs(chkX.z - anchorPos.z) <= 3LL * 65536LL) &&
                             (llabs(chkY.z - anchorPos.z) <= 3LL * 65536LL);
            if(flatEnough){
                // Mix biome-matched races (all pack members share a coherent camp race or paired scout)
                int campRace = pickBiomeHostileRace(biome, campH);
                static const int kOffX[4] = { 0, 4, -4, 2 };
                static const int kOffY[4] = { 0, 3, -2, -5 };
                for(unsigned i = present; i < extra; i++){
                    unsigned h = wgHash2D(zx, zy, (0xA11CE000u ^ (worldSeed * 1664525u)) + i * 977u);
                    int jx = (int)(h % 5u) - 2;
                    int jy = (int)((h >> 4) % 5u) - 2;
                    int lx = anchorX + kOffX[i & 3u] + jx;
                    int ly = anchorY + kOffY[i & 3u] + jy;
                    if(lx < 6) lx = 6; if(lx > 57) lx = 57;
                    if(ly < 6) ly = 6; if(ly > 57) ly = 57;
                    LongVec3 pos = {0, 0, 0};
                    getPos(zone, &pos, lx, ly);
                    if(pos.z <= 2LL * 65536LL || llabs(pos.z - anchorPos.z) > 4LL * 65536LL) continue;

                    BYTE *sp = (BYTE*)gameNew(0x950);
                    if(!sp) break;
                    spCtor(sp);
                    *(LongVec3*)(sp + 0x00) = pos;
                    *(float*)(sp + 0x18) = (float)(h % 360u) * 0.01745329f;
                    *(int*)(sp + 0x1C) = HOSTILE;
                    *(int*)(sp + 0x20) = (i == 0u || (h & 3u)) ? campRace : pickBiomeHostileRace(biome, h);
                    *(int*)(sp + 0x24) = calcSpawnMobLevel(ring, h);
                    *(int*)(sp + 0x28) = 0;
                    *(int*)(sp + 0x2C) = -1;
                    *(int*)(sp + 0x30) = SPAWN_BOOST_MARK;
                    *(IntVec2*)(sp + 0x8F8) = (IntVec2){zx, zy};

                    genApp((int*)(sp + 0x20), sp + 0x50, NULL, 0);
                    genData(
                        *(int*)(sp + 0x1C),
                        *(int*)(sp + 0x20),
                        *(int*)(sp + 0x24),
                        *(int*)(sp + 0x58),
                        *(int*)(sp + 0x28),
                        (char*)(sp + 0x34),
                        (char*)(sp + 0x35),
                        sp + 0x110,
                        sp + 0x8C0,
                        (int*)(sp + 0x8D8),
                        sp + 0x8E0,
                        sp + 0x7F0
                    );
                    addSp(zone, sp);
                    AcquireSRWLockExclusive(&g_spawnBoostLock);
                    rememberBoostSpawnPtr(sp);
                    ReleaseSRWLockExclusive(&g_spawnBoostLock);
                    added++;
                }
            }
        }
        if(added){
            static LONG packLogCount;
            if(InterlockedIncrement(&packLogCount) <= 8) report("worldgen organic pack mobs", added);
            AcquireSRWLockExclusive(&g_spawnBoostLock);
            rememberSpawnBoostZone(zx, zy);
            ReleaseSRWLockExclusive(&g_spawnBoostLock);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void stripBoostSpawnsFromZone(BYTE *zone){
    if(!zone || !g_gameBase) return;
    BYTE *spawns[64];
    uint64_t keys[64];
    int n = 0;
    __try {
        BYTE *head = *(BYTE**)(zone + 0x460);
        if(!head) return;
        BYTE *stack[64];
        int spn = 0;
        BYTE *node = *(BYTE**)(head + 0x08);
        int guard = 0;
        while(node && node != head && guard++ < 4096 && n < 64){
            if(*(BYTE*)(node + 0x19)) break;
            BYTE *spawn = *(BYTE**)(node + 0x28);
            if(spawnIsBoosted(spawn)){
                spawns[n] = spawn;
                keys[n] = *(uint64_t*)(spawn + 0x38);
                n++;
            }
            BYTE *right = *(BYTE**)(node + 0x10);
            if(right && right != head && !*(BYTE*)(right + 0x19) && spn < 64) stack[spn++] = right;
            node = *(BYTE**)node;
            if((!node || node == head || *(BYTE*)(node + 0x19)) && spn) node = stack[--spn];
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return; }

    typedef uint64_t (*EraseFn)(void*, void*);
    typedef void (*SpDtorFn)(void*);
    typedef void (*SizedFreeFn)(void*, size_t);
    EraseFn eraseSp = (EraseFn)(g_gameBase + 0x2FF4F0);
    SpDtorFn spDtor = (SpDtorFn)(g_gameBase + 0x118D30);
    SizedFreeFn sizedFree = (SizedFreeFn)(g_gameBase + 0x393488);
    for(int i = 0; i < n; i++){
        __try {
            eraseSp(zone + 0x460, &keys[i]);
            spDtor(spawns[i]);
            sizedFree(spawns[i], 0x950);
            forgetBoostSpawnPtr(spawns[i]);
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
}

static void hookZoneSave(void *world, void *zone){
    typedef void (*Fn)(void*, void*);
    if(zone) stripBoostSpawnsFromZone((BYTE*)zone);
    if(g_origZoneSave) ((Fn)g_origZoneSave)(world, zone);
}
