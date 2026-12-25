// ThaiRPG-Swap.c — Native Win32 Per-World world.db Swapper & Steam Relauncher (Zero PowerShell)
// Launched by LevelPoints.dll with: ThaiRPG-Swap.exe "<gameDir>\Save\ThaiRPG_Worlds\swap_req.ini"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "WorldProtect.h"

static FILE *g_log = NULL;

static void logMsg(const char *msg){
    if(!g_log) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(g_log, "[%04u-%02u-%02u %02u:%02u:%02u] %s\n",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, msg);
    fflush(g_log);
}

static void logMsgW(const char *tag, const wchar_t *val){
    if(!g_log) return;
    char utf8[1024] = {0};
    if(val && val[0]) WideCharToMultiByte(CP_UTF8, 0, val, -1, utf8, (int)sizeof(utf8) - 1, NULL, NULL);
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(g_log, "[%04u-%02u-%02u %02u:%02u:%02u] %s: %s\n",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, tag, utf8);
    fflush(g_log);
}

static int isValidIdW(const wchar_t *id){
    if(!id || !id[0]) return 0;
    size_t len = 0;
    for(const wchar_t *p = id; *p; p++, len++){
        wchar_t c = *p;
        int ok = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
                 (c >= L'0' && c <= L'9') || c == L'_' || c == L'-';
        if(!ok) return 0;
    }
    return (len > 0 && len < 64) ? 1 : 0;
}

static void clearPending(const wchar_t *iniPath){
    WritePrivateProfileStringW(L"WorldSelect", L"PendingEnter",   L"0",  iniPath);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingSlot",    L"-1", iniPath);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingWorldId", L"",   iniPath);
    WritePrivateProfileStringW(L"WorldSelect", L"PendingTime",    L"0",  iniPath);
}

static void setIniU(const wchar_t *iniPath, const wchar_t *sec, const wchar_t *key, unsigned val){
    wchar_t buf[32];
    swprintf(buf, 32, L"%u", val);
    WritePrivateProfileStringW(sec, key, buf, iniPath);
}

static int isFileExistsW(const wchar_t *path){
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
}

static int isCubeWorldRunning(DWORD ignorePid){
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if(snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof pe;
    int found = 0;
    if(Process32FirstW(snap, &pe)){
        do {
            if(pe.th32ProcessID != ignorePid && _wcsicmp(pe.szExeFile, L"cubeworld.exe") == 0){
                found = 1;
                break;
            }
        } while(Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static int replaceJsonStringValue(const char *src, size_t srcLen, const char *key, const char *newVal,
                                  char **outBuf, size_t *outLen){
    char needle[128];
    _snprintf(needle, sizeof needle, "\"%s\"", key);
    needle[sizeof(needle) - 1] = 0;
    size_t nlen = strlen(needle);
    const char *p = src;
    const char *end = src + srcLen;
    while(p + nlen < end){
        const char *hit = strstr(p, needle);
        if(!hit) break;
        const char *c = hit + nlen;
        while(c < end && (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n')) c++;
        if(c < end && *c == ':'){
            c++;
            while(c < end && (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n')) c++;
            if(c < end && *c == '"'){
                const char *valStart = c + 1;
                const char *valEnd = valStart;
                while(valEnd < end && *valEnd != '"'){
                    if(*valEnd == '\\' && valEnd + 1 < end) valEnd += 2;
                    else valEnd++;
                }
                if(valEnd < end && *valEnd == '"'){
                    size_t prefix = (size_t)(valStart - src);
                    size_t vlen = strlen(newVal);
                    size_t suffix = (size_t)(end - valEnd);
                    char *nb = (char*)malloc(prefix + vlen + suffix + 1);
                    if(!nb) return 0;
                    memcpy(nb, src, prefix);
                    memcpy(nb + prefix, newVal, vlen);
                    memcpy(nb + prefix + vlen, valEnd, suffix);
                    nb[prefix + vlen + suffix] = 0;
                    *outBuf = nb;
                    *outLen = prefix + vlen + suffix;
                    return 1;
                }
            }
        }
        p = hit + nlen;
    }
    return 0;
}

static int updateWorldsJsonActive(const wchar_t *regPath, const char *targetId, const char *lastPlayed){
    FILE *f = _wfopen(regPath, L"rb");
    if(!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if(sz <= 0 || sz > 4 * 1024 * 1024){ fclose(f); return 0; }
    char *buf = (char*)malloc((size_t)sz + 1);
    if(!buf){ fclose(f); return 0; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[got] = 0;

    char *cur = buf;
    size_t curLen = got;
    char *next = NULL;
    size_t nextLen = 0;
    int updated = 0;
    if(replaceJsonStringValue(cur, curLen, "activeId", targetId, &next, &nextLen)){
        free(cur); cur = next; curLen = nextLen; updated = 1;
    }

    // Update target world's lastPlayed inside its object if found
    if(lastPlayed && lastPlayed[0]){
        char idNeedle[128];
        _snprintf(idNeedle, sizeof idNeedle, "\"%s\"", targetId);
        idNeedle[sizeof(idNeedle) - 1] = 0;
        const char *idHit = strstr(cur, idNeedle);
        if(idHit){
            const char *objEnd = strchr(idHit, '}');
            const char *lpKey = strstr(idHit, "\"lastPlayed\"");
            if(lpKey && (!objEnd || lpKey < objEnd)){
                size_t lpOff = (size_t)(lpKey - cur);
                char *lpNext = NULL;
                size_t lpNextLen = 0;
                if(replaceJsonStringValue(cur + lpOff, curLen - lpOff, "lastPlayed", lastPlayed, &lpNext, &lpNextLen)){
                    char *merged = (char*)malloc(lpOff + lpNextLen + 1);
                    if(merged){
                        memcpy(merged, cur, lpOff);
                        memcpy(merged + lpOff, lpNext, lpNextLen);
                        merged[lpOff + lpNextLen] = 0;
                        free(cur);
                        cur = merged;
                        curLen = lpOff + lpNextLen;
                    }
                    free(lpNext);
                }
            }
        }
    }

    int ok = 0;
    if(updated){
        wchar_t tmpPath[MAX_PATH];
        swprintf(tmpPath, MAX_PATH, L"%ls.tmp", regPath);
        FILE *out = _wfopen(tmpPath, L"wb");
        if(out){
            fwrite(cur, 1, curLen, out);
            int err = ferror(out);
            fclose(out);
            if(!err && MoveFileExW(tmpPath, regPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)){
                ok = 1;
            }else{
                DeleteFileW(tmpPath);
            }
        }
    }
    free(cur);
    return ok;
}

static void stripQuotes(wchar_t *s){
    size_t len = wcslen(s);
    while(len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t' || s[len - 1] == L'\r' || s[len - 1] == L'\n')) s[--len] = 0;
    if(len >= 2 && s[0] == L'"' && s[len - 1] == L'"'){
        memmove(s, s + 1, (len - 2) * sizeof(wchar_t));
        s[len - 2] = 0;
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShow){
    (void)hInst; (void)hPrev; (void)nShow;
    wchar_t reqPath[MAX_PATH] = {0};
    if(!lpCmdLine || !lpCmdLine[0]) return 10;
    wcsncpy(reqPath, lpCmdLine, MAX_PATH - 1);
    stripQuotes(reqPath);
    if(!isFileExistsW(reqPath)) return 11;

    wchar_t gameDir[MAX_PATH] = {0}, oldIdW[80] = {0}, targetIdW[80] = {0}, lastPlayW[40] = {0};
    GetPrivateProfileStringW(L"Swap", L"GameDir",    L"", gameDir,   MAX_PATH, reqPath);
    GetPrivateProfileStringW(L"Swap", L"OldId",      L"", oldIdW,    80,       reqPath);
    GetPrivateProfileStringW(L"Swap", L"TargetId",   L"", targetIdW, 80,       reqPath);
    GetPrivateProfileStringW(L"Swap", L"LastPlayed", L"", lastPlayW, 40,       reqPath);
    DWORD pid      = (DWORD)GetPrivateProfileIntW(L"Swap", L"Pid",      0, reqPath);
    int useSteam   = (int)GetPrivateProfileIntW(L"Swap", L"UseSteam",   1, reqPath); // 0=direct, 1=steam, 2=no relaunch (test)
    unsigned wgEn  = (unsigned)GetPrivateProfileIntW(L"Swap", L"EnableWorldGen",    0, reqPath);
    unsigned wgNo  = (unsigned)GetPrivateProfileIntW(L"Swap", L"NoOcean",           0, reqPath);
    unsigned wgSp  = (unsigned)GetPrivateProfileIntW(L"Swap", L"UnrestrictedSpawn", 0, reqPath);
    unsigned wgBm  = (unsigned)GetPrivateProfileIntW(L"Swap", L"BiomeMode",         0, reqPath);
    unsigned wgTs  = (unsigned)GetPrivateProfileIntW(L"Swap", L"TerrainScalePct", 100, reqPath);
    unsigned wgMb  = (unsigned)GetPrivateProfileIntW(L"Swap", L"ExtraMobSpawns",    0, reqPath);
    unsigned wgSd  = (unsigned)GetPrivateProfileIntW(L"Swap", L"WorldSeed",         0, reqPath);
    unsigned wgAu  = (unsigned)GetPrivateProfileIntW(L"Swap", L"AutoRandomSeed",    0, reqPath);

    wchar_t worldsDir[MAX_PATH], logPath[MAX_PATH], liveDb[MAX_PATH], oldDb[MAX_PATH], targetDb[MAX_PATH];
    wchar_t regPath[MAX_PATH], iniPath[MAX_PATH], exePath[MAX_PATH];
    swprintf(worldsDir, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds", gameDir);
    CreateDirectoryW(worldsDir, NULL);
    swprintf(logPath,   MAX_PATH, L"%ls\\swap.log", worldsDir);
    g_log = _wfopen(logPath, L"ab");
    logMsg("=== ThaiRPG-Swap started ===");
    logMsgW("GameDir", gameDir);
    logMsgW("OldId", oldIdW);
    logMsgW("TargetId", targetIdW);

    swprintf(iniPath,   MAX_PATH, L"%ls\\Mods\\LevelPoints.ini", gameDir);
    swprintf(regPath,   MAX_PATH, L"%ls\\worlds.json", worldsDir);
    swprintf(liveDb,    MAX_PATH, L"%ls\\Save\\world.db", gameDir);
    swprintf(oldDb,     MAX_PATH, L"%ls\\%ls.db", worldsDir, oldIdW);
    swprintf(targetDb,  MAX_PATH, L"%ls\\%ls.db", worldsDir, targetIdW);
    swprintf(exePath,   MAX_PATH, L"%ls\\cubeworld.exe", gameDir);

    if(!gameDir[0] || !isValidIdW(oldIdW) || !isValidIdW(targetIdW)){
        logMsg("ERROR: invalid GameDir or world ID");
        clearPending(iniPath);
        DeleteFileW(reqPath);
        if(g_log) fclose(g_log);
        return 12;
    }

    // 1. Wait for game PID to exit cleanly
    if(pid > 0){
        HANDLE hProc = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if(hProc){
            DWORD wr = WaitForSingleObject(hProc, 20000);
            CloseHandle(hProc);
            if(wr != WAIT_OBJECT_0){
                logMsg("ERROR: timed out waiting for cubeworld.exe exit");
                clearPending(iniPath);
                DeleteFileW(reqPath);
                if(g_log) fclose(g_log);
                return 1;
            }
            logMsg("Game process exited cleanly");
        }
    }

    // 2. Wait for Save\world.db to unlock completely
    if(isFileExistsW(liveDb)){
        int unlocked = 0;
        for(int i = 0; i < 20; i++){
            HANDLE hf = CreateFileW(liveDb, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            if(hf != INVALID_HANDLE_VALUE){
                CloseHandle(hf);
                unlocked = 1;
                break;
            }
            Sleep(200);
        }
        if(!unlocked){
            logMsg("ERROR: Save\\world.db still locked");
            clearPending(iniPath);
            DeleteFileW(reqPath);
            if(g_log) fclose(g_log);
            return 2;
        }
    }

    // 3. Protected swap: snapshot first, park any existing destination, never overwrite a world .db
    if(_wcsicmp(oldIdW, targetIdW) != 0){
        char oldIdA[80] = {0}, targetIdA[80] = {0};
        WideCharToMultiByte(CP_UTF8, 0, oldIdW, -1, oldIdA, (int)sizeof(oldIdA) - 1, NULL, NULL);
        WideCharToMultiByte(CP_UTF8, 0, targetIdW, -1, targetIdA, (int)sizeof(targetIdA) - 1, NULL, NULL);
        if(!wpSafeSwapWorldDb(gameDir, oldIdA, targetIdA)){
            logMsg("ERROR: protected world.db swap failed; existing world files were not overwritten");
            clearPending(iniPath);
            DeleteFileW(reqPath);
            if(g_log) fclose(g_log);
            return 3;
        }
        logMsg("Protected world.db swap OK");
        if(!isFileExistsW(liveDb)){
            logMsg("Target world has no .db yet — Cube World will generate a fresh world.db at (0,0)");
        }
    }

    // 4. Update [WorldGen] in Mods\LevelPoints.ini
    setIniU(iniPath, L"WorldGen", L"EnableWorldGen",    wgEn ? 1u : 0u);
    setIniU(iniPath, L"WorldGen", L"NoOcean",           wgNo ? 1u : 0u);
    setIniU(iniPath, L"WorldGen", L"UnrestrictedSpawn", wgSp ? 1u : 0u);
    setIniU(iniPath, L"WorldGen", L"BiomeMode",         wgBm);
    setIniU(iniPath, L"WorldGen", L"TerrainScalePct",   wgTs);
    setIniU(iniPath, L"WorldGen", L"ExtraMobSpawns",    wgMb);
    setIniU(iniPath, L"WorldGen", L"WorldSeed",         wgSd);
    setIniU(iniPath, L"WorldGen", L"AutoRandomSeed",    wgAu ? 1u : 0u);

    // 5. Update worlds.json activeId & lastPlayed atomically
    char targetIdA[80] = {0}, lastPlayA[40] = {0};
    WideCharToMultiByte(CP_UTF8, 0, targetIdW, -1, targetIdA, (int)sizeof(targetIdA) - 1, NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, lastPlayW, -1, lastPlayA, (int)sizeof(lastPlayA) - 1, NULL, NULL);
    int jOk = updateWorldsJsonActive(regPath, targetIdA, lastPlayA);
    logMsg(jOk ? "Updated worlds.json activeId OK" : "WARN: worlds.json update skipped/failed");

    DeleteFileW(reqPath);

    // 6. Relaunch Cube World (skip when UseSteam == 2 for automated testing)
    if(useSteam == 2){
        logMsg("DONE (no-relaunch test mode)");
        if(g_log) fclose(g_log);
        return 0;
    }

    Sleep(1200);
    if(useSteam == 1){
        logMsg("Relaunching via steam://rungameid/1128000");
        HINSTANCE sh = ShellExecuteW(NULL, L"open", L"steam://rungameid/1128000", NULL, gameDir, SW_SHOWNORMAL);
        int launched = ((INT_PTR)sh > 32);
        if(launched){
            for(int i = 0; i < 30; i++){
                if(isCubeWorldRunning(pid)){
                    logMsg("Steam relaunched cubeworld.exe OK");
                    if(g_log) fclose(g_log);
                    return 0;
                }
                Sleep(250);
            }
        }
        logMsg("Steam relaunch did not start process in time; falling back to direct cubeworld.exe");
    }

    if(isFileExistsW(exePath)){
        STARTUPINFOW si; memset(&si, 0, sizeof si); si.cb = sizeof si;
        PROCESS_INFORMATION pi; memset(&pi, 0, sizeof pi);
        wchar_t cmd[MAX_PATH + 4];
        swprintf(cmd, MAX_PATH + 4, L"\"%ls\"", exePath);
        if(CreateProcessW(exePath, cmd, NULL, NULL, FALSE, 0, NULL, gameDir, &si, &pi)){
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            logMsg("Direct cubeworld.exe launch OK");
        }else{
            logMsg("ERROR: direct cubeworld.exe launch failed");
            clearPending(iniPath);
        }
    }
    logMsg("DONE");
    if(g_log) fclose(g_log);
    return 0;
}
