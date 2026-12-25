// ThaiRPG Overhaul v3.5 — Multi-World Registry, Per-World HomeRegion & Safe Swapper
// Shares exact Save\ThaiRPG_Worlds\worlds.json + <id>.db format with Setup-ThaiRPG.bat.
#pragma once

enum {
    WS_MAX_WORLDS          = 32,
    WS_NAME_MAX            = 32,
    WS_PENDING_TTL_SEC     = 90,
    WS_CELL_BASE_REGION    = 100000,
    WS_CELL_STRIDE_REGIONS = 512,
    WS_CELL_RADIUS_REGIONS = 240,
    WS_CELL_MIN_BOUND      = 99760   // WS_CELL_BASE_REGION - WS_CELL_RADIUS_REGIONS
};

typedef struct {
    char id[64];
    wchar_t name[64];
    unsigned cellId; // 0 = Open World (world_default), >= 1 = isolated Seed World cell
    unsigned seed;
    unsigned enableWorldGen;
    unsigned noOcean;
    unsigned unrestrictedSpawn;
    unsigned autoRandomSeed;
    unsigned biomeMode;
    unsigned terrainScalePct;
    unsigned extraMobSpawns;
    char createdAt[32];
    char lastPlayed[32];
    int dbExists;
    uint64_t dbSizeBytes;
} WorldProfile;

typedef struct {
    char activeId[64];
    unsigned nextCellId;
    int count;
    WorldProfile worlds[WS_MAX_WORLDS];
} WorldRegistry;

typedef struct {
    int active;
    int slot;
    char worldId[64];
    uint64_t timestampSec;
} PendingWorldEnter;

static wchar_t g_wsGameDir[MAX_PATH];
static char g_activeWorldId[64] = "world_default";

static void wsSetGameDir(const wchar_t *gameDir){
    if(!gameDir){ g_wsGameDir[0] = 0; return; }
    wcsncpy(g_wsGameDir, gameDir, MAX_PATH - 1);
    g_wsGameDir[MAX_PATH - 1] = 0;
    size_t len = wcslen(g_wsGameDir);
    while(len > 0 && (g_wsGameDir[len - 1] == L'\\' || g_wsGameDir[len - 1] == L'/')){
        g_wsGameDir[--len] = 0;
    }
}

static void wsInitGameDir(const wchar_t *iniOrExePath){
    if(!iniOrExePath || !iniOrExePath[0]) return;
    wchar_t tmp[MAX_PATH];
    wcsncpy(tmp, iniOrExePath, MAX_PATH - 1);
    tmp[MAX_PATH - 1] = 0;
    wchar_t *mods = wcsstr(tmp, L"\\Mods\\");
    if(mods){
        *mods = 0;
        wsSetGameDir(tmp);
        return;
    }
    wchar_t *slash = wcsrchr(tmp, L'\\');
    if(slash){
        *slash = 0;
        wsSetGameDir(tmp);
    }
}

static void wsFormatNow(char *out, size_t cap){
    SYSTEMTIME st;
    GetLocalTime(&st);
    _snprintf(out, cap, "%04u-%02u-%02u %02u:%02u",
              (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
              (unsigned)st.wHour, (unsigned)st.wMinute);
    out[cap - 1] = 0;
}

static uint64_t wsNowUnixSec(void){
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER ui;
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    if(ui.QuadPart < 116444736000000000ULL) return 0;
    return (ui.QuadPart - 116444736000000000ULL) / 10000000ULL;
}

static void wsEnsureWorldsDir(void){
    if(!g_wsGameDir[0]) return;
    wchar_t p[MAX_PATH];
    swprintf(p, MAX_PATH, L"%ls\\Save", g_wsGameDir);
    CreateDirectoryW(p, NULL);
    swprintf(p, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds", g_wsGameDir);
    CreateDirectoryW(p, NULL);
}

static void wsGetRegistryPath(wchar_t *out, size_t cap){
    swprintf(out, cap, L"%ls\\Save\\ThaiRPG_Worlds\\worlds.json", g_wsGameDir);
}

static void wsGetWorldDbPath(const char *id, int isActive, wchar_t *out, size_t cap){
    if(isActive){
        swprintf(out, cap, L"%ls\\Save\\world.db", g_wsGameDir);
    }else{
        swprintf(out, cap, L"%ls\\Save\\ThaiRPG_Worlds\\%hs.db", g_wsGameDir, id);
    }
}

#include "WorldProtect.h"

static void wsRefreshDbStats(WorldRegistry *reg){
    if(!reg || !g_wsGameDir[0]) return;
    for(int i = 0; i < reg->count; i++){
        wchar_t dbp[MAX_PATH];
        int isAct = (strcmp(reg->worlds[i].id, reg->activeId) == 0);
        wsGetWorldDbPath(reg->worlds[i].id, isAct, dbp, MAX_PATH);
        WIN32_FILE_ATTRIBUTE_DATA info;
        if(GetFileAttributesExW(dbp, GetFileExInfoStandard, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)){
            reg->worlds[i].dbExists = 1;
            reg->worlds[i].dbSizeBytes = ((uint64_t)info.nFileSizeHigh << 32) | (uint64_t)info.nFileSizeLow;
        }else{
            reg->worlds[i].dbExists = 0;
            reg->worlds[i].dbSizeBytes = 0;
        }
    }
}

static int wsIsValidId(const char *id){
    if(!id || !id[0]) return 0;
    size_t len = 0;
    for(const char *p = id; *p; p++, len++){
        char c = *p;
        int ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                 (c >= '0' && c <= '9') || c == '_' || c == '-';
        if(!ok || len >= 60) return 0;
    }
    return len > 0;
}

static int wsFindById(const WorldRegistry *reg, const char *id){
    if(!reg || !id || !id[0]) return -1;
    for(int i = 0; i < reg->count; i++){
        if(strcmp(reg->worlds[i].id, id) == 0) return i;
    }
    return -1;
}

static void wsProfileToWorldGen(const WorldProfile *p, WorldGenConfig *out){
    if(!p || !out) return;
    initWorldGenDefaults(out);
    out->enableWorldGen    = p->enableWorldGen ? 1u : 0u;
    out->noOcean           = p->noOcean ? 1u : 0u;
    out->unrestrictedSpawn = p->unrestrictedSpawn ? 1u : 0u;
    out->biomeMode         = min(p->biomeMode, (unsigned)(WG_BIOME_COUNT - 1));
    out->terrainScalePct   = sanitizeTerrainScale(p->terrainScalePct);
    out->extraMobSpawns    = min(p->extraMobSpawns, 4u);
    out->worldSeed         = min(p->seed, 999999999u);
    out->autoRandomSeed    = p->autoRandomSeed ? 1u : 0u;
}

static void wsWorldGenToProfile(const WorldGenConfig *wg, WorldProfile *p){
    if(!wg || !p) return;
    p->seed              = min(wg->worldSeed, 999999999u);
    p->enableWorldGen    = wg->enableWorldGen ? 1u : 0u;
    p->noOcean           = wg->noOcean ? 1u : 0u;
    p->unrestrictedSpawn = wg->unrestrictedSpawn ? 1u : 0u;
    p->autoRandomSeed    = wg->autoRandomSeed ? 1u : 0u;
    p->biomeMode         = min(wg->biomeMode, (unsigned)(WG_BIOME_COUNT - 1));
    p->terrainScalePct   = sanitizeTerrainScale(wg->terrainScalePct);
    p->extraMobSpawns    = min(wg->extraMobSpawns, 4u);
}

// ============================================================
// Minimal Zero-Dependency JSON Parser (UTF-8 + \uXXXX Thai)
// ============================================================
static const char *wsSkipWs(const char *p){
    while(p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    return p;
}

static int wsHexVal(char c){
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if(c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static const char *wsParseJsonStringUtf8(const char *p, char *out, size_t cap){
    p = wsSkipWs(p);
    if(!p) return NULL;
    if(strncmp(p, "null", 4) == 0){
        if(cap > 0) out[0] = 0;
        return p + 4;
    }
    if(*p != '"') return NULL;
    p++;
    size_t n = 0;
    while(*p && *p != '"'){
        if(*p == '\\'){
            p++;
            if(!*p) return NULL;
            if(*p == '"' || *p == '\\' || *p == '/'){
                if(n + 1 < cap) out[n++] = *p;
                p++;
            }else if(*p == 'n'){
                if(n + 1 < cap) out[n++] = '\n';
                p++;
            }else if(*p == 'r'){
                if(n + 1 < cap) out[n++] = '\r';
                p++;
            }else if(*p == 't'){
                if(n + 1 < cap) out[n++] = '\t';
                p++;
            }else if(*p == 'u'){
                if(!p[1] || !p[2] || !p[3] || !p[4]) return NULL;
                int h0 = wsHexVal(p[1]), h1 = wsHexVal(p[2]), h2 = wsHexVal(p[3]), h3 = wsHexVal(p[4]);
                if(h0 < 0 || h1 < 0 || h2 < 0 || h3 < 0) return NULL;
                unsigned cp = (unsigned)((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                p += 5;
                // Handle UTF-16 surrogate pair if present (bounds-checked before reading ahead)
                if(cp >= 0xD800u && cp <= 0xDBFFu && p[0] == '\\' && p[1] == 'u'){
                    if(!p[2] || !p[3] || !p[4] || !p[5]) return NULL;
                    int l0 = wsHexVal(p[2]), l1 = wsHexVal(p[3]), l2 = wsHexVal(p[4]), l3 = wsHexVal(p[5]);
                    if(l0 < 0 || l1 < 0 || l2 < 0 || l3 < 0) return NULL;
                    unsigned lo = (unsigned)((l0 << 12) | (l1 << 8) | (l2 << 4) | l3);
                    if(lo >= 0xDC00u && lo <= 0xDFFFu){
                        cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
                        p += 6;
                    }
                }
                if(cp < 0x80u){
                    if(n + 1 < cap) out[n++] = (char)cp;
                }else if(cp < 0x800u){
                    if(n + 2 < cap){
                        out[n++] = (char)(0xC0u | (cp >> 6));
                        out[n++] = (char)(0x80u | (cp & 0x3Fu));
                    }
                }else if(cp < 0x10000u){
                    if(n + 3 < cap){
                        out[n++] = (char)(0xE0u | (cp >> 12));
                        out[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
                        out[n++] = (char)(0x80u | (cp & 0x3Fu));
                    }
                }else{
                    if(n + 4 < cap){
                        out[n++] = (char)(0xF0u | (cp >> 18));
                        out[n++] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
                        out[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
                        out[n++] = (char)(0x80u | (cp & 0x3Fu));
                    }
                }
            }else{
                if(n + 1 < cap) out[n++] = *p;
                p++;
            }
        }else{
            if(n + 1 < cap) out[n++] = *p;
            p++;
        }
    }
    if(*p != '"') return NULL;
    if(cap > 0) out[n] = 0;
    return p + 1;
}

static const char *wsSkipJsonValue(const char *p);

static const char *wsSkipJsonValue(const char *p){
    p = wsSkipWs(p);
    if(!p || !*p) return NULL;
    if(*p == '"'){
        char dummy[4];
        return wsParseJsonStringUtf8(p, dummy, sizeof dummy);
    }
    if(*p == '{'){
        p = wsSkipWs(p + 1);
        if(*p == '}') return p + 1;
        while(*p){
            char k[4];
            p = wsParseJsonStringUtf8(wsSkipWs(p), k, sizeof k);
            if(!p) return NULL;
            p = wsSkipWs(p);
            if(*p != ':') return NULL;
            p = wsSkipJsonValue(p + 1);
            if(!p) return NULL;
            p = wsSkipWs(p);
            if(*p == ',') { p++; continue; }
            if(*p == '}') return p + 1;
            return NULL;
        }
        return NULL;
    }
    if(*p == '['){
        p = wsSkipWs(p + 1);
        if(*p == ']') return p + 1;
        while(*p){
            p = wsSkipJsonValue(p);
            if(!p) return NULL;
            p = wsSkipWs(p);
            if(*p == ',') { p++; continue; }
            if(*p == ']') return p + 1;
            return NULL;
        }
        return NULL;
    }
    while(*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
    return p;
}

static const char *wsParseJsonBool(const char *p, unsigned *out){
    p = wsSkipWs(p);
    if(strncmp(p, "null", 4) == 0){ *out = 0; return p + 4; }
    if(strncmp(p, "true", 4) == 0){ *out = 1; return p + 4; }
    if(strncmp(p, "false", 5) == 0){ *out = 0; return p + 5; }
    if(*p >= '0' && *p <= '9'){
        unsigned v = (unsigned)strtoul(p, (char**)&p, 10);
        *out = v ? 1u : 0u;
        return p;
    }
    return NULL;
}

static const char *wsParseJsonUint(const char *p, unsigned *out){
    p = wsSkipWs(p);
    if(strncmp(p, "null", 4) == 0){ *out = 0; return p + 4; }
    if(*p == '-'){
        long v = strtol(p, (char**)&p, 10);
        *out = v > 0 ? (unsigned)v : 0u;
        return p;
    }
    if(*p >= '0' && *p <= '9'){
        *out = (unsigned)strtoul(p, (char**)&p, 10);
        return p;
    }
    return NULL;
}

static void wsUtf8ToWide(const char *utf8, wchar_t *out, size_t cap){
    if(!out || !cap) return;
    out[0] = 0;
    if(!utf8 || !utf8[0]) return;
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, out, (int)cap);
    if(n <= 0){
        out[0] = 0;
    }else{
        out[cap - 1] = 0;
    }
}

static const char *wsParseWorldObject(const char *p, WorldProfile *wp){
    memset(wp, 0, sizeof *wp);
    wp->terrainScalePct = 100;
    wp->cellId = 0xFFFFFFFFu; // Sentinel to distinguish explicit "cellId": 0 from missing legacy v3.5 field
    p = wsSkipWs(p);
    if(!p || *p != '{') return NULL;
    p = wsSkipWs(p + 1);
    if(*p == '}') return p + 1;
    while(*p){
        char key[64] = {0};
        p = wsParseJsonStringUtf8(wsSkipWs(p), key, sizeof key);
        if(!p) return NULL;
        p = wsSkipWs(p);
        if(*p != ':') return NULL;
        p = wsSkipWs(p + 1);
        if(strcmp(key, "id") == 0){
            p = wsParseJsonStringUtf8(p, wp->id, sizeof wp->id);
        }else if(strcmp(key, "cellId") == 0){
            p = wsParseJsonUint(p, &wp->cellId);
        }else if(strcmp(key, "name") == 0){
            char nb[256] = {0};
            p = wsParseJsonStringUtf8(p, nb, sizeof nb);
            if(p) wsUtf8ToWide(nb, wp->name, 64);
        }else if(strcmp(key, "seed") == 0){
            p = wsParseJsonUint(p, &wp->seed);
            if(wp->seed > 999999999u) wp->seed = 999999999u;
        }else if(strcmp(key, "enableWorldGen") == 0){
            p = wsParseJsonBool(p, &wp->enableWorldGen);
        }else if(strcmp(key, "noOcean") == 0){
            p = wsParseJsonBool(p, &wp->noOcean);
        }else if(strcmp(key, "unrestrictedSpawn") == 0){
            p = wsParseJsonBool(p, &wp->unrestrictedSpawn);
        }else if(strcmp(key, "autoRandomSeed") == 0){
            p = wsParseJsonBool(p, &wp->autoRandomSeed);
        }else if(strcmp(key, "biomeMode") == 0){
            p = wsParseJsonUint(p, &wp->biomeMode);
            if(wp->biomeMode >= WG_BIOME_COUNT) wp->biomeMode = WG_BIOME_VANILLA;
        }else if(strcmp(key, "terrainScalePct") == 0){
            p = wsParseJsonUint(p, &wp->terrainScalePct);
            wp->terrainScalePct = sanitizeTerrainScale(wp->terrainScalePct);
        }else if(strcmp(key, "extraMobSpawns") == 0){
            p = wsParseJsonUint(p, &wp->extraMobSpawns);
            if(wp->extraMobSpawns > 4u) wp->extraMobSpawns = 4u;
        }else if(strcmp(key, "createdAt") == 0){
            p = wsParseJsonStringUtf8(p, wp->createdAt, sizeof wp->createdAt);
        }else if(strcmp(key, "lastPlayed") == 0){
            p = wsParseJsonStringUtf8(p, wp->lastPlayed, sizeof wp->lastPlayed);
        }else{
            p = wsSkipJsonValue(p);
        }
        if(!p) return NULL;
        p = wsSkipWs(p);
        if(*p == ',') { p++; continue; }
        if(*p == '}') return p + 1;
        return NULL;
    }
    return NULL;
}

static int wsParseRegistryJson(const char *json, WorldRegistry *reg){
    memset(reg, 0, sizeof *reg);
    if(!json) return 0;
    const char *p = json;
    // Skip UTF-8 BOM if present
    if((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    p = wsSkipWs(p);
    if(*p != '{') return 0;
    p = wsSkipWs(p + 1);
    while(*p && *p != '}'){
        char key[64] = {0};
        p = wsParseJsonStringUtf8(wsSkipWs(p), key, sizeof key);
        if(!p) return 0;
        p = wsSkipWs(p);
        if(*p != ':') return 0;
        p = wsSkipWs(p + 1);
        if(strcmp(key, "activeId") == 0){
            p = wsParseJsonStringUtf8(p, reg->activeId, sizeof reg->activeId);
        }else if(strcmp(key, "nextCellId") == 0){
            p = wsParseJsonUint(p, &reg->nextCellId);
        }else if(strcmp(key, "worlds") == 0){
            if(*p == '['){
                p = wsSkipWs(p + 1);
                if(*p == ']'){
                    p++;
                }else{
                    while(*p){
                        WorldProfile wp;
                        p = wsParseWorldObject(p, &wp);
                        if(!p) return 0;
                        if(wsIsValidId(wp.id) && reg->count < WS_MAX_WORLDS){
                            if(!wp.name[0]) wcscpy(wp.name, L"โลกไม่มีชื่อ");
                            reg->worlds[reg->count++] = wp;
                        }
                        p = wsSkipWs(p);
                        if(*p == ',') { p++; continue; }
                        if(*p == ']') { p++; break; }
                        return 0;
                    }
                }
            }else if(*p == '{'){
                // PowerShell ConvertTo-Json edge case: single-item array serialized as object
                WorldProfile wp;
                p = wsParseWorldObject(p, &wp);
                if(!p) return 0;
                if(wsIsValidId(wp.id) && reg->count < WS_MAX_WORLDS){
                    if(!wp.name[0]) wcscpy(wp.name, L"โลกไม่มีชื่อ");
                    reg->worlds[reg->count++] = wp;
                }
            }else{
                p = wsSkipJsonValue(p);
            }
        }else{
            p = wsSkipJsonValue(p);
        }
        if(!p) return 0;
        p = wsSkipWs(p);
        if(*p == ',') { p++; continue; }
        if(*p == '}') break;
        return 0;
    }
    if(reg->count <= 0) return 0;
    if(!wsIsValidId(reg->activeId) || wsFindById(reg, reg->activeId) < 0){
        strcpy(reg->activeId, reg->worlds[0].id);
    }
    // Ensure valid non-colliding cellIds (explicit "cellId": 0 stays 0 for v3.7 separate-DB worlds;
    // only legacy v3.5 entries missing the "cellId" key get auto-assigned monotonic cell IDs)
    unsigned maxCell = 0;
    for(int i = 0; i < reg->count; i++){
        if(strcmp(reg->worlds[i].id, "world_default") == 0){
            reg->worlds[i].cellId = 0;
        }else if(reg->worlds[i].cellId != 0xFFFFFFFFu && reg->worlds[i].cellId > maxCell){
            maxCell = reg->worlds[i].cellId;
        }
    }
    if(reg->nextCellId <= maxCell) reg->nextCellId = maxCell + 1u;
    if(reg->nextCellId < 1u) reg->nextCellId = 1u;
    for(int i = 0; i < reg->count; i++){
        if(strcmp(reg->worlds[i].id, "world_default") != 0 && reg->worlds[i].cellId == 0xFFFFFFFFu){
            reg->worlds[i].cellId = reg->nextCellId++;
        }
    }
    return 1;
}

static void wsWriteJsonEscapedUtf8(FILE *f, const char *s){
    fputc('"', f);
    if(s){
        for(const unsigned char *p = (const unsigned char*)s; *p; p++){
            if(*p == '"') fputs("\\\"", f);
            else if(*p == '\\') fputs("\\\\", f);
            else if(*p == '\n') fputs("\\n", f);
            else if(*p == '\r') fputs("\\r", f);
            else if(*p == '\t') fputs("\\t", f);
            else if(*p < 0x20) fprintf(f, "\\u%04x", (unsigned)*p);
            else fputc(*p, f);
        }
    }
    fputc('"', f);
}

static void wsWriteJsonEscapedWide(FILE *f, const wchar_t *w){
    char utf8[256] = {0};
    if(w && w[0]){
        WideCharToMultiByte(CP_UTF8, 0, w, -1, utf8, (int)sizeof(utf8) - 1, NULL, NULL);
    }
    wsWriteJsonEscapedUtf8(f, utf8);
}

static int wsSaveRegistry(const WorldRegistry *reg){
    if(!reg || reg->count <= 0 || !g_wsGameDir[0]) return 0;
    wsEnsureWorldsDir();
    wchar_t dstPath[MAX_PATH], tmpPath[MAX_PATH];
    wsGetRegistryPath(dstPath, MAX_PATH);
    swprintf(tmpPath, MAX_PATH, L"%ls.tmp", dstPath);

    FILE *f = _wfopen(tmpPath, L"wb");
    if(!f) return 0;
    fputs("{\n  \"activeId\": ", f);
    wsWriteJsonEscapedUtf8(f, reg->activeId);
    fprintf(f, ",\n  \"nextCellId\": %u,\n  \"worlds\": [\n", reg->nextCellId ? reg->nextCellId : 1u);
    for(int i = 0; i < reg->count; i++){
        const WorldProfile *w = &reg->worlds[i];
        fputs("    {\n", f);
        fputs("      \"id\": ", f); wsWriteJsonEscapedUtf8(f, w->id); fputs(",\n", f);
        fputs("      \"name\": ", f); wsWriteJsonEscapedWide(f, w->name); fputs(",\n", f);
        fprintf(f, "      \"cellId\": %u,\n", w->cellId);
        fprintf(f, "      \"seed\": %u,\n", min(w->seed, 999999999u));
        fprintf(f, "      \"enableWorldGen\": %s,\n", w->enableWorldGen ? "true" : "false");
        fprintf(f, "      \"noOcean\": %s,\n", w->noOcean ? "true" : "false");
        fprintf(f, "      \"unrestrictedSpawn\": %s,\n", w->unrestrictedSpawn ? "true" : "false");
        fprintf(f, "      \"autoRandomSeed\": %s,\n", w->autoRandomSeed ? "true" : "false");
        fprintf(f, "      \"biomeMode\": %u,\n", min(w->biomeMode, (unsigned)(WG_BIOME_COUNT - 1)));
        fprintf(f, "      \"terrainScalePct\": %u,\n", sanitizeTerrainScale(w->terrainScalePct));
        fprintf(f, "      \"extraMobSpawns\": %u,\n", min(w->extraMobSpawns, 4u));
        fputs("      \"createdAt\": ", f); wsWriteJsonEscapedUtf8(f, w->createdAt); fputs(",\n", f);
        fputs("      \"lastPlayed\": ", f); wsWriteJsonEscapedUtf8(f, w->lastPlayed); fputs("\n", f);
        fprintf(f, "    }%s\n", (i + 1 < reg->count) ? "," : "");
    }
    fputs("  ]\n}\n", f);
    int ferr = ferror(f);
    fclose(f);
    if(ferr){ DeleteFileW(tmpPath); return 0; }
    if(!MoveFileExW(tmpPath, dstPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmpPath);
        return 0;
    }
    return 1;
}

static int wsLoadRegistry(WorldRegistry *reg, const WorldGenConfig *fallbackWg){
    if(!reg) return 0;
    memset(reg, 0, sizeof *reg);
    if(!g_wsGameDir[0]) return 0;

    wchar_t path[MAX_PATH];
    wsGetRegistryPath(path, MAX_PATH);
    int fileExists = (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES);
    FILE *f = _wfopen(path, L"rb");
    if(f){
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if(sz > 0 && sz < 512 * 1024){
            char *buf = (char*)calloc((size_t)sz + 2, 1);
            if(buf){
                size_t rd = fread(buf, 1, (size_t)sz, f);
                buf[rd] = 0;
                int ok = wsParseRegistryJson(buf, reg);
                free(buf);
                fclose(f);
                if(ok){
                    wsRefreshDbStats(reg);
                    return 1;
                }
                f = NULL;
            }
        }
        if(f) fclose(f);
        // Existing worlds.json was corrupt: back it up before bootstrapping so user data is never silently lost
        wchar_t bakPath[MAX_PATH];
        swprintf(bakPath, MAX_PATH, L"%ls.corrupt.bak", path);
        CopyFileW(path, bakPath, FALSE);
    }else if(fileExists){
        // File exists but could not be opened (transient lock/sharing violation): never clobber!
        return 0;
    }

    // Auto-bootstrap default world matching SetupGUI.ps1 Load-WorldRegistry
    strcpy(reg->activeId, "world_default");
    reg->nextCellId = 1u;
    reg->count = 1;
    WorldProfile *def = &reg->worlds[0];
    memset(def, 0, sizeof *def);
    strcpy(def->id, "world_default");
    def->cellId = 0;
    wcscpy(def->name, L"โลกหลัก (โลกเดิม)");
    if(fallbackWg){
        wsWorldGenToProfile(fallbackWg, def);
    }else{
        def->terrainScalePct = 100;
    }
    wsFormatNow(def->createdAt, sizeof def->createdAt);
    strcpy(def->lastPlayed, def->createdAt);
    wsSaveRegistry(reg);
    wsRefreshDbStats(reg);
    return 1;
}

static int wsSyncActiveWorldGen(WorldRegistry *reg, const WorldGenConfig *wg){
    if(!reg || !wg) return 0;
    int idx = wsFindById(reg, reg->activeId);
    if(idx < 0) return 0;
    wsWorldGenToProfile(wg, &reg->worlds[idx]);
    return wsSaveRegistry(reg);
}

static int wsCreateWorld(WorldRegistry *reg, const wchar_t *name, const WorldGenConfig *wg, int *outIdx){
    if(!reg || !wg || reg->count >= WS_MAX_WORLDS) return 0;
    WorldProfile wp;
    memset(&wp, 0, sizeof wp);

    SYSTEMTIME st;
    GetLocalTime(&st);
    static unsigned wsIdSeq = 0;
    unsigned r = 0;
    if(rand_s(&r) != 0) r = (unsigned)GetTickCount64();
    unsigned suffix = 100u + ((r ^ (++wsIdSeq * 131u)) % 900u);
    _snprintf(wp.id, sizeof wp.id, "world_%04u%02u%02u_%02u%02u%02u_%03u",
              (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
              (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond, suffix);
    wp.id[sizeof(wp.id) - 1] = 0;
    // Ensure uniqueness within registry and never reuse an existing world .db filename
    while(wsFindById(reg, wp.id) >= 0 || wpWorldDbExists(g_wsGameDir, wp.id)){
        suffix = 100u + ((suffix + 1u) % 900u);
        _snprintf(wp.id, sizeof wp.id, "world_%04u%02u%02u_%02u%02u%02u_%03u",
                  (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
                  (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond, suffix);
    }

    // Trim leading/trailing spaces from name
    wchar_t cleaned[64] = {0};
    if(name){
        const wchar_t *s = name;
        while(*s == L' ' || *s == L'\t') s++;
        wcsncpy(cleaned, s, WS_NAME_MAX);
        cleaned[WS_NAME_MAX] = 0;
        size_t len = wcslen(cleaned);
        while(len > 0 && (cleaned[len - 1] == L' ' || cleaned[len - 1] == L'\t')) cleaned[--len] = 0;
    }
    if(cleaned[0]){
        wcscpy(wp.name, cleaned);
    }else{
        swprintf(wp.name, 64, L"โลกใหม่ #%d", reg->count + 1);
    }

    wsWorldGenToProfile(wg, &wp);
    // Assign each created world its own isolated region cell (while still keeping its own world.db)
    // because Cube World Steam 1.0 generates terrain/towns/names deterministically from (rx, ry).
    if(reg->nextCellId < 1u) reg->nextCellId = 1u;
    wp.cellId = reg->nextCellId++;
    wp.autoRandomSeed = 0u; // Keep a stable seed so terrain stays consistent with this world's .db
    wsFormatNow(wp.createdAt, sizeof wp.createdAt);
    strcpy(wp.lastPlayed, wp.createdAt);
    wp.dbExists = 0;
    wp.dbSizeBytes = 0;

    int idx = reg->count++;
    reg->worlds[idx] = wp;
    if(!wsSaveRegistry(reg)){
        reg->count--;
        reg->nextCellId--;
        return 0;
    }
    if(outIdx) *outIdx = idx;
    return 1;
}

static int wsDeleteWorld(WorldRegistry *reg, int idx){
    if(!reg || idx < 0 || idx >= reg->count) return 0;
    if(reg->count <= 1) return 0;
    if(!wsIsValidId(reg->worlds[idx].id)) return 0;
    if(strcmp(reg->worlds[idx].id, "world_default") == 0) return 0;
    if(strcmp(reg->worlds[idx].id, reg->activeId) == 0) return 0;

    WorldProfile removed = reg->worlds[idx];
    for(int i = idx; i + 1 < reg->count; i++){
        reg->worlds[i] = reg->worlds[i + 1];
    }
    reg->count--;
    if(!wsSaveRegistry(reg)){
        // Roll back in-memory registry on save failure
        for(int i = reg->count; i > idx; i--){
            reg->worlds[i] = reg->worlds[i - 1];
        }
        reg->worlds[idx] = removed;
        reg->count++;
        return 0;
    }

    if(g_wsGameDir[0]){
        if(!wpBackupSnapshot(g_wsGameDir, L"delete")) return 0;
        if(!wpParkDeletedWorldDb(g_wsGameDir, removed.id)) return 0;
    }
    return 1;
}

static void wsHomeRegionKey(const char *worldId, wchar_t *outKey, size_t cap){
    if(!outKey || !cap) return;
    if(!worldId || !worldId[0] || strcmp(worldId, "world_default") == 0){
        wcsncpy(outKey, L"home", cap - 1);
        outKey[cap - 1] = 0;
    }else{
        swprintf(outKey, cap, L"home_%hs", worldId);
        outKey[cap - 1] = 0;
    }
}

// ============================================================
// v3.6 Cell Coordinate Partitioning & Per-World Character Position Memory
// ============================================================
static void wsCellOriginRegion(unsigned cellId, int *outRx, int *outRy){
    if(cellId == 0u){
        if(outRx) *outRx = 0;
        if(outRy) *outRy = 0;
        return;
    }
    unsigned k = cellId - 1u;
    int gx = (int)(k % 16u);
    int gy = (int)(k / 16u);
    if(outRx) *outRx = WS_CELL_BASE_REGION + gx * WS_CELL_STRIDE_REGIONS;
    if(outRy) *outRy = WS_CELL_BASE_REGION + gy * WS_CELL_STRIDE_REGIONS;
}

static int wsFloorDivI64(int64_t a, int64_t b){
    int64_t q = a / b;
    int64_t r = a % b;
    if(r != 0 && ((r < 0) != (b < 0))) q--;
    return (int)q;
}

static int wsPosInWorldCell(unsigned cellId, int64_t dotX, int64_t dotY){
    const int64_t DOTS_PER_REGION = 4096LL * 65536LL;
    int rx = wsFloorDivI64(dotX, DOTS_PER_REGION);
    int ry = wsFloorDivI64(dotY, DOTS_PER_REGION);
    if(cellId == 0u){
        // Custom cells live far outside normal Open World spawn range (>= +100000, +100000)
        // with radius 240 -> rx>=99760 && ry>=99760. All 4 quadrants inside +/-99759 belong to Open World!
        return (rx < WS_CELL_MIN_BOUND || ry < WS_CELL_MIN_BOUND) ? 1 : 0;
    }
    int ox = 0, oy = 0;
    wsCellOriginRegion(cellId, &ox, &oy);
    int dx = rx - ox; if(dx < 0) dx = -dx;
    int dy = ry - oy; if(dy < 0) dy = -dy;
    return (dx < WS_CELL_RADIUS_REGIONS && dy < WS_CELL_RADIUS_REGIONS) ? 1 : 0;
}

static int wsFindWorldByRegion(const WorldRegistry *reg, int rx, int ry){
    if(!reg || reg->count <= 0) return -1;
    int defaultIdx = -1;
    for(int i = 0; i < reg->count; i++){
        if(reg->worlds[i].cellId == 0u){
            if(strcmp(reg->worlds[i].id, "world_default") == 0 || defaultIdx < 0) defaultIdx = i;
            continue;
        }
        int ox = 0, oy = 0;
        wsCellOriginRegion(reg->worlds[i].cellId, &ox, &oy);
        int dx = rx - ox; if(dx < 0) dx = -dx;
        int dy = ry - oy; if(dy < 0) dy = -dy;
        if(dx < WS_CELL_RADIUS_REGIONS && dy < WS_CELL_RADIUS_REGIONS) return i;
    }
    return (rx < WS_CELL_MIN_BOUND || ry < WS_CELL_MIN_BOUND) ? defaultIdx : -1;
}

static void wsSaveCharWorldPos(const wchar_t *ini, const wchar_t *charKey, const char *worldId,
                               int64_t x, int64_t y, int64_t z){
    if(!ini || !ini[0] || !charKey || !charKey[0] || !wsIsValidId(worldId)) return;
    wchar_t pKey[80], val[96];
    swprintf(pKey, 80, L"pos_%hs", worldId);
    swprintf(val, 96, L"%lld,%lld,%lld", (long long)x, (long long)y, (long long)z);
    WritePrivateProfileStringW(charKey, pKey, val, ini);
}

static int wsLoadCharWorldPos(const wchar_t *ini, const wchar_t *charKey, const char *worldId,
                              int64_t *outX, int64_t *outY, int64_t *outZ){
    if(!ini || !ini[0] || !charKey || !charKey[0] || !wsIsValidId(worldId)) return 0;
    wchar_t pKey[80], val[96] = {0};
    swprintf(pKey, 80, L"pos_%hs", worldId);
    GetPrivateProfileStringW(charKey, pKey, L"", val, 96, ini);
    if(!val[0]) return 0;
    long long x = 0, y = 0, z = 0;
    if(swscanf(val, L"%lld,%lld,%lld", &x, &y, &z) != 3) return 0;
    if(outX) *outX = (int64_t)x;
    if(outY) *outY = (int64_t)y;
    if(outZ) *outZ = (int64_t)z;
    return 1;
}

// ============================================================
// Pending Auto-Enter Flag ([WorldSelect] in Mods\LevelPoints.ini)
// ============================================================
static void wsClearPendingEnter(const wchar_t *ini){
    if(!ini || !ini[0]) return;
    WritePrivateProfileStringW(L"WorldSelect", L"PendingEnter",   L"0", ini);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingSlot",    L"-1", ini);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingWorldId", L"", ini);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingTime",    L"0", ini);
}

static int wsSavePendingEnter(const wchar_t *ini, int slot, const char *worldId, uint64_t nowSec){
    if(!ini || !ini[0] || slot < 0 || slot > 256 || !wsIsValidId(worldId)) return 0;
    wchar_t bSlot[24], bId[80], bTime[32];
    swprintf(bSlot, 24, L"%d", slot);
    swprintf(bId, 80, L"%hs", worldId);
    swprintf(bTime, 32, L"%llu", (unsigned long long)nowSec);
    int ok = 1;
    ok &= WritePrivateProfileStringW(L"WorldSelect", L"PendingEnter",   L"1",   ini) != 0;
    ok &= WritePrivateProfileStringW(L"WorldSelect", L"PendingSlot",    bSlot,  ini) != 0;
    ok &= WritePrivateProfileStringW(L"WorldSelect", L"PendingWorldId", bId,    ini) != 0;
    ok &= WritePrivateProfileStringW(L"WorldSelect", L"PendingTime",    bTime,  ini) != 0;
    return ok;
}

static int wsLoadPendingEnter(const wchar_t *ini, uint64_t nowSec, PendingWorldEnter *out){
    if(out) memset(out, 0, sizeof *out);
    if(!ini || !ini[0]) return 0;
    unsigned pe = GetPrivateProfileIntW(L"WorldSelect", L"PendingEnter", 0, ini);
    if(!pe) return 0;

    wchar_t bSlot[24] = {0}, bId[80] = {0}, bTime[32] = {0};
    GetPrivateProfileStringW(L"WorldSelect", L"PendingSlot",    L"",  bSlot, 24, ini);
    GetPrivateProfileStringW(L"WorldSelect", L"PendingWorldId", L"",  bId,   80, ini);
    GetPrivateProfileStringW(L"WorldSelect", L"PendingTime",    L"0", bTime, 32, ini);

    wchar_t *endp = NULL;
    long slotL = bSlot[0] ? wcstol(bSlot, &endp, 10) : -1;
    int validSlot = (bSlot[0] && endp != bSlot && *endp == 0 && slotL >= 0 && slotL <= 256);
    char idUtf8[64] = {0};
    if(bId[0]) WideCharToMultiByte(CP_UTF8, 0, bId, -1, idUtf8, (int)sizeof(idUtf8) - 1, NULL, NULL);
    uint64_t ts = _wcstoui64(bTime, NULL, 10);
    if(!validSlot || !wsIsValidId(idUtf8) || ts == 0 || nowSec < ts || (nowSec - ts) > WS_PENDING_TTL_SEC){
        wsClearPendingEnter(ini);
        return 0;
    }
    if(out){
        out->active = 1;
        out->slot = (int)slotL;
        strcpy(out->worldId, idUtf8);
        out->timestampSec = ts;
    }
    return 1;
}
