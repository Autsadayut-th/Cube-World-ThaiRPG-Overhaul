// ThaiRPG v3.8 — world overwrite protection
// Never REPLACE an existing world .db. Park the old file, snapshot first, then move.
#pragma once

static int wpFileExistsW(const wchar_t *path){
    DWORD a;
    if(!path || !path[0]) return 0;
    a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
}

static void wpStamp(wchar_t *out, size_t cap){
    SYSTEMTIME st;
    static volatile LONG seq;
    unsigned n;
    GetLocalTime(&st);
    n = (unsigned)InterlockedIncrement(&seq);
    swprintf(out, cap, L"%04u%02u%02u_%02u%02u%02u_%03u_%04u",
             (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
             (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond,
             (unsigned)st.wMilliseconds, n % 10000u);
}

static void wpWorldsDir(const wchar_t *gameDir, wchar_t *out, size_t cap){
    swprintf(out, cap, L"%ls\\Save\\ThaiRPG_Worlds", gameDir);
}

static void wpBackupRoot(const wchar_t *gameDir, wchar_t *out, size_t cap){
    wchar_t worlds[MAX_PATH];
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    swprintf(out, cap, L"%ls\\backups", worlds);
}

static void wpEnsureProtectDirs(const wchar_t *gameDir){
    wchar_t saveDir[MAX_PATH], worlds[MAX_PATH], backups[MAX_PATH], parked[MAX_PATH], deleted[MAX_PATH];
    if(!gameDir || !gameDir[0]) return;
    swprintf(saveDir, MAX_PATH, L"%ls\\Save", gameDir);
    CreateDirectoryW(saveDir, NULL);
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    CreateDirectoryW(worlds, NULL);
    wpBackupRoot(gameDir, backups, MAX_PATH);
    CreateDirectoryW(backups, NULL);
    swprintf(parked, MAX_PATH, L"%ls\\parked", backups);
    CreateDirectoryW(parked, NULL);
    swprintf(deleted, MAX_PATH, L"%ls\\deleted", backups);
    CreateDirectoryW(deleted, NULL);
}

static int wpCopyIfExists(const wchar_t *src, const wchar_t *dst){
    if(!wpFileExistsW(src)) return 1;
    return CopyFileW(src, dst, TRUE) ? 1 : 0;
}

static int wpBackupSnapshot(const wchar_t *gameDir, const wchar_t *tag){
    wchar_t stamp[40], backups[MAX_PATH], snap[MAX_PATH], worlds[MAX_PATH];
    wchar_t liveDb[MAX_PATH], jsonPath[MAX_PATH], dst[MAX_PATH], pattern[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    if(!gameDir || !gameDir[0]) return 0;
    wpEnsureProtectDirs(gameDir);
    wpStamp(stamp, 40);
    wpBackupRoot(gameDir, backups, MAX_PATH);
    swprintf(snap, MAX_PATH, L"%ls\\%ls_%ls", backups, tag && tag[0] ? tag : L"snap", stamp);
    if(!CreateDirectoryW(snap, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return 0;

    swprintf(liveDb, MAX_PATH, L"%ls\\Save\\world.db", gameDir);
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    swprintf(jsonPath, MAX_PATH, L"%ls\\worlds.json", worlds);
    swprintf(dst, MAX_PATH, L"%ls\\world.db", snap);
    if(!wpCopyIfExists(liveDb, dst)) return 0;
    swprintf(dst, MAX_PATH, L"%ls\\world.db-wal", snap);
    {
        wchar_t srcWal[MAX_PATH];
        swprintf(srcWal, MAX_PATH, L"%ls-wal", liveDb);
        if(!wpCopyIfExists(srcWal, dst)) return 0;
    }
    swprintf(dst, MAX_PATH, L"%ls\\worlds.json", snap);
    if(!wpCopyIfExists(jsonPath, dst)) return 0;

    swprintf(pattern, MAX_PATH, L"%ls\\*.db", worlds);
    h = FindFirstFileW(pattern, &fd);
    if(h != INVALID_HANDLE_VALUE){
        do {
            wchar_t src[MAX_PATH];
            if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            swprintf(src, MAX_PATH, L"%ls\\%ls", worlds, fd.cFileName);
            swprintf(dst, MAX_PATH, L"%ls\\%ls", snap, fd.cFileName);
            if(!wpCopyIfExists(src, dst)){
                FindClose(h);
                return 0;
            }
        } while(FindNextFileW(h, &fd));
        FindClose(h);
    }
    return 1;
}

static int wpParkIfExists(const wchar_t *gameDir, const wchar_t *path){
    wchar_t stamp[40], backups[MAX_PATH], parked[MAX_PATH], dest[MAX_PATH];
    const wchar_t *name;
    if(!wpFileExistsW(path)) return 1;
    wpEnsureProtectDirs(gameDir);
    wpStamp(stamp, 40);
    wpBackupRoot(gameDir, backups, MAX_PATH);
    swprintf(parked, MAX_PATH, L"%ls\\parked", backups);
    name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    swprintf(dest, MAX_PATH, L"%ls\\%ls.%ls", parked, name, stamp);
    if(!MoveFileExW(path, dest, MOVEFILE_WRITE_THROUGH)) return 0;
    return 1;
}

static int wpSafeMoveFile(const wchar_t *gameDir, const wchar_t *src, const wchar_t *dst){
    int i;
    if(!src || !dst) return 0;
    if(!wpFileExistsW(src)) return 1;
    if(wpFileExistsW(dst) && !wpParkIfExists(gameDir, dst)) return 0;
    for(i = 0; i < 25; i++){
        if(MoveFileExW(src, dst, MOVEFILE_WRITE_THROUGH)) return 1;
        Sleep(40);
    }
    return 0;
}

static int wpSafeMoveDbFamily(const wchar_t *gameDir, const wchar_t *srcDb, const wchar_t *dstDb){
    wchar_t srcWal[MAX_PATH], dstWal[MAX_PATH], srcShm[MAX_PATH], dstShm[MAX_PATH];
    if(!wpSafeMoveFile(gameDir, srcDb, dstDb)) return 0;
    swprintf(srcWal, MAX_PATH, L"%ls-wal", srcDb);
    swprintf(dstWal, MAX_PATH, L"%ls-wal", dstDb);
    swprintf(srcShm, MAX_PATH, L"%ls-shm", srcDb);
    swprintf(dstShm, MAX_PATH, L"%ls-shm", dstDb);
    wpSafeMoveFile(gameDir, srcWal, dstWal);
    wpSafeMoveFile(gameDir, srcShm, dstShm);
    return 1;
}

static int wpFilesIdenticalW(const wchar_t *a, const wchar_t *b){
    HANDLE ha, hb;
    LARGE_INTEGER sa, sb;
    BYTE ba[4096], bb[4096];
    DWORD na = 0, nb = 0;
    int same = 1;
    if(!wpFileExistsW(a) || !wpFileExistsW(b)) return 0;
    ha = CreateFileW(a, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    hb = CreateFileW(b, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if(ha == INVALID_HANDLE_VALUE || hb == INVALID_HANDLE_VALUE){
        if(ha != INVALID_HANDLE_VALUE) CloseHandle(ha);
        if(hb != INVALID_HANDLE_VALUE) CloseHandle(hb);
        return 0;
    }
    if(!GetFileSizeEx(ha, &sa) || !GetFileSizeEx(hb, &sb) || sa.QuadPart != sb.QuadPart) same = 0;
    while(same){
        if(!ReadFile(ha, ba, sizeof ba, &na, NULL) || !ReadFile(hb, bb, sizeof bb, &nb, NULL) || na != nb){
            same = 0;
            break;
        }
        if(na == 0) break;
        if(memcmp(ba, bb, na) != 0) same = 0;
    }
    CloseHandle(ha);
    CloseHandle(hb);
    return same;
}

static int wpSafeSwapWorldDb(const wchar_t *gameDir, const char *oldId, const char *targetId){
    wchar_t liveDb[MAX_PATH], oldDb[MAX_PATH], targetDb[MAX_PATH], worlds[MAX_PATH];
    int movedOld = 0;
    if(!gameDir || !gameDir[0] || !oldId || !targetId) return 0;
    if(strcmp(oldId, targetId) == 0) return 1;
    wpEnsureProtectDirs(gameDir);

    swprintf(liveDb, MAX_PATH, L"%ls\\Save\\world.db", gameDir);
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    swprintf(oldDb, MAX_PATH, L"%ls\\%hs.db", worlds, oldId);
    swprintf(targetDb, MAX_PATH, L"%ls\\%hs.db", worlds, targetId);

    if(wpFileExistsW(liveDb) && wpFileExistsW(targetDb) && wpFilesIdenticalW(liveDb, targetDb))
        return 0;
    if(!wpBackupSnapshot(gameDir, L"swap")) return 0;

    if(wpFileExistsW(liveDb)){
        if(!wpSafeMoveDbFamily(gameDir, liveDb, oldDb)) return 0;
        movedOld = 1;
        if(wpFileExistsW(liveDb)) return 0;
    }
    if(wpFileExistsW(targetDb)){
        if(!wpSafeMoveDbFamily(gameDir, targetDb, liveDb)){
            if(movedOld) wpSafeMoveDbFamily(gameDir, oldDb, liveDb);
            return 0;
        }
    }
    return 1;
}

static int wpParkDeletedWorldDb(const wchar_t *gameDir, const char *worldId){
    wchar_t src[MAX_PATH], worlds[MAX_PATH], backups[MAX_PATH], deleted[MAX_PATH], dest[MAX_PATH], stamp[40];
    if(!gameDir || !worldId || !worldId[0]) return 0;
    wpEnsureProtectDirs(gameDir);
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    swprintf(src, MAX_PATH, L"%ls\\%hs.db", worlds, worldId);
    if(!wpFileExistsW(src)) return 1;
    wpStamp(stamp, 40);
    wpBackupRoot(gameDir, backups, MAX_PATH);
    swprintf(deleted, MAX_PATH, L"%ls\\deleted", backups);
    swprintf(dest, MAX_PATH, L"%ls\\%hs.%ls.db", deleted, worldId, stamp);
    return MoveFileExW(src, dest, MOVEFILE_WRITE_THROUGH) ? 1 : 0;
}

static int wpWorldDbExists(const wchar_t *gameDir, const char *worldId){
    wchar_t path[MAX_PATH], worlds[MAX_PATH];
    if(!gameDir || !worldId) return 0;
    wpWorldsDir(gameDir, worlds, MAX_PATH);
    swprintf(path, MAX_PATH, L"%ls\\%hs.db", worlds, worldId);
    return wpFileExistsW(path);
}
